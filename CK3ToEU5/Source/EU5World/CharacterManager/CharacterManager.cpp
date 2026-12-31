#include "CharacterManager.h"
#include "CharacterManager/CK3Character.h"
#include "CharacterManager/CK3CharacterManager.h"
#include "CountryManager/EU5Country.h"
#include "CultureManager/CK3Culture.h"
#include "DynastyManager/CK3Dynasty.h"
#include "DynastyManager/CK3House.h"
#include "HeirSelectionLoader/HeirSelectionLoader.h"
#include "LocationManager/LocationManager.h"
#include "Log.h"
#include "ReligionManager/CK3Faith.h"
#include "ReligionManager/CK3Rite.h"
#include "TitleManager/Title.h"
#include <algorithm>
#include <cmath>
#include <ranges>
#include <set>

void EU5::CharacterManager::importRulers(const std::map<std::string, std::shared_ptr<Country>>& countries,
	 CultureManager& cultureManager,
	 const mappers::TraitMapper& traitMapper,
	 const RegionManager& regionManager,
	 const EU5LocalizationLoader& eu5Localizations,
	 const date& conversionDate,
	 const date& startDate)
{
	Log(LogLevel::Info) << "-> Bringing the rulers along.";
	const auto yearShift = CharacterManager::yearShift(conversionDate, startDate);
	if (yearShift > 0)
		Log(LogLevel::Info) << "<> The game starts " << yearShift << " years after the save. Birthdays move with it.";
	else if (yearShift < 0)
		Log(LogLevel::Info) << "<> The game starts " << -yearShift << " years before the save. Birthdays move with it.";

	for (const auto& [tag, country]: countries)
	{
		const auto& title = country->getSourceTitle();
		if (!title)
			continue;
		auto& details = country->getDetails();
		const auto& ruler = title->getHolder();
		if (!ruler || ruler->isDead())
			continue;
		details.ruler = importCharacter(*ruler, *country, cultureManager, traitMapper, regionManager, eu5Localizations, yearShift, startDate);
		const auto& eu5Ruler = getCharacter(details.ruler);
		// A ruler of several realms (a personal union) belongs to the one of their primary title.
		if (const auto& primary = ruler->getPrimaryTitle(); primary && primary->getName() == title->getName())
			eu5Ruler->getDetails().tag = tag;
		// CK3's title date is the day its holder got it: the start of the reign. EU5 allows a ruler more traits the longer they have
		// reigned (see rulerTraitSlots), so the mapper may hand out only as many.
		auto slots = 0;
		if (title->getCreationDate() != date())
		{
			details.reignStart = pickReignStart(title->getCreationDate(), ruler->getBirthDate(), yearShift, startDate);
			slots = rulerTraitSlots(*details.reignStart, startDate);
		}
		if (slots > 0) // The mapper takes 0 for "no limit".
			eu5Ruler->getDetails().rulerTraits = traitMapper.getEU5Traits("ruler", ruler->getTraits(), slots);

		if (const auto& spouse = ruler->getSpouse(); spouse && !spouse->isDead())
		{
			details.consort = importCharacter(*spouse, *country, cultureManager, traitMapper, regionManager, eu5Localizations, yearShift, startDate);
			// Each is the other's spouse: EU5 wants the marriage on both characters.
			eu5Ruler->getDetails().spouse = details.consort;
			getCharacter(details.consort)->getDetails().spouse = details.ruler;
		}

		for (const auto& heir: title->getHeirs())
			if (heir && !heir->isDead() && heir->getID() != ruler->getID())
			{
				details.heir = importCharacter(*heir, *country, cultureManager, traitMapper, regionManager, eu5Localizations, yearShift, startDate);
				break;
			}
	}
	Log(LogLevel::Info) << "<> " << characters.size() << " characters of " << dynasties.size() << " dynasties come along.";
}

void EU5::CharacterManager::importFamilies(const std::map<std::string, std::shared_ptr<Country>>& countries,
	 const CK3::CharacterManager& ck3Characters,
	 CultureManager& cultureManager,
	 const mappers::TraitMapper& traitMapper,
	 const RegionManager& regionManager,
	 const EU5LocalizationLoader& eu5Localizations,
	 const date& conversionDate,
	 const date& startDate)
{
	const auto yearShift = CharacterManager::yearShift(conversionDate, startDate);
	const auto before = characters.size();

	// CK3's characters list their children, not their parents. We turn that around: child -> parents.
	std::map<long long, std::vector<std::shared_ptr<CK3::Character>>> parents;
	for (const auto& character: ck3Characters.getCharacters() | std::views::values)
		if (character)
			for (const auto childID: character->getChildrenIDs())
				parents[childID].emplace_back(character);

	// The heirs' spouses go first: a princess married to the heir of another realm belongs there, not with her father.
	for (const auto& country: countries | std::views::values)
	{
		const auto& heir = getSourceCharacter(country->getDetails().heir, ck3Characters);
		if (!heir || !heir->getSpouse() || heir->getSpouse()->isDead())
			continue;
		const auto& spouseKey = importCharacter(*heir->getSpouse(), *country, cultureManager, traitMapper, regionManager, eu5Localizations, yearShift, startDate);
		marry(*getCharacter(country->getDetails().heir), *getCharacter(spouseKey));
	}

	for (const auto& country: countries | std::views::values)
		for (const auto& key: {country->getDetails().ruler, country->getDetails().heir})
		{
			const auto& character = getSourceCharacter(key, ck3Characters);
			if (!character)
				continue;
			if (const auto& parentsItr = parents.find(character->getID()); parentsItr != parents.end())
				for (const auto& parent: parentsItr->second)
					importCharacter(*parent, *country, cultureManager, traitMapper, regionManager, eu5Localizations, yearShift, startDate);
		}

	// Those of the ruler's own house go before the rest: the children of a princess who married abroad belong with their father's
	// family, if that one comes along too.
	const auto& branches = collectBranches(countries, ck3Characters, parents);
	for (const auto ownHouse: {true, false})
		for (const auto& [tag, branch]: branches)
		{
			const auto& country = countries.at(tag);
			const auto& rulerHouseID = country->getSourceTitle()->getHolder()->getHouseID();
			for (const auto& relative: branch)
				if ((rulerHouseID && relative->getHouseID() == rulerHouseID) == ownHouse)
					importCharacter(*relative, *country, cultureManager, traitMapper, regionManager, eu5Localizations, yearShift, startDate);
		}

	// With all the relatives in their places, those they married join them. A second wife's husband is left to his first.
	for (const auto& branch: branches | std::views::values)
		for (const auto& relative: branch)
		{
			const auto& spouse = relative->getSpouse();
			if (relative->isDead() || !spouse || spouse->isDead() || !spouse->getSpouse() || spouse->getSpouse()->getID() != relative->getID())
				continue;
			const auto& character = getCharacter(importedCharacters.at(relative->getID()));
			const auto& countryItr = countries.find(character->getDetails().tag);
			if (countryItr == countries.end())
				continue;
			const auto& spouseKey =
				 importCharacter(*spouse, *countryItr->second, cultureManager, traitMapper, regionManager, eu5Localizations, yearShift, startDate);
			marry(*character, *getCharacter(spouseKey));
		}

	// Fathers and mothers are set for everyone who came along, not only for the families above: a king's son who rules a realm of his
	// own is still his son.
	for (const auto& character: characters)
	{
		if (!character->getSourceID())
			continue;
		const auto& parentsItr = parents.find(*character->getSourceID());
		if (parentsItr == parents.end())
			continue;
		for (const auto& parent: parentsItr->second)
			if (const auto& keyItr = importedCharacters.find(parent->getID()); keyItr != importedCharacters.end())
				(parent->isFemale() ? character->getDetails().mother : character->getDetails().father) = keyItr->second;
	}
	characters = orderParentsFirst(characters);
	Log(LogLevel::Info) << "<> " << characters.size() - before << " relatives of rulers and heirs come along.";
}

std::map<std::string, std::vector<std::shared_ptr<CK3::Character>>> EU5::CharacterManager::collectBranches(
	 const std::map<std::string, std::shared_ptr<Country>>& countries,
	 const CK3::CharacterManager& ck3Characters,
	 const std::map<long long, std::vector<std::shared_ptr<CK3::Character>>>& parents) const
{
	std::set<long long> headIDs;
	for (const auto& country: countries | std::views::values)
		for (const auto& key: {country->getDetails().ruler, country->getDetails().heir})
			if (const auto& head = getSourceCharacter(key, ck3Characters); head)
				headIDs.emplace(head->getID());

	std::map<std::string, std::vector<std::shared_ptr<CK3::Character>>> branches;
	for (const auto& [tag, country]: countries)
	{
		std::map<long long, bool> visited;
		for (const auto& key: {country->getDetails().ruler, country->getDetails().heir})
		{
			const auto& head = getSourceCharacter(key, ck3Characters);
			if (!head)
				continue;
			collectDescendants(*head, ck3Characters, headIDs, visited, branches[tag]);
			// Brothers and sisters are the parents' other descendants.
			if (const auto& parentsItr = parents.find(head->getID()); parentsItr != parents.end())
				for (const auto& parent: parentsItr->second)
					collectDescendants(*parent, ck3Characters, headIDs, visited, branches[tag]);
		}
	}
	return branches;
}

bool EU5::CharacterManager::collectDescendants(const CK3::Character& ancestor,
	 const CK3::CharacterManager& ck3Characters,
	 const std::set<long long>& headIDs,
	 std::map<long long, bool>& visited,
	 std::vector<std::shared_ptr<CK3::Character>>& descendants)
{
	auto anyoneLives = false;
	for (const auto childID: ancestor.getChildrenIDs())
	{
		const auto& child = ck3Characters.getCharacter(childID);
		if (!child)
			continue;
		if (headIDs.contains(childID))
		{
			anyoneLives = true;
			continue;
		}
		// Marking the child before looking at its children also stops us on a broken save, where someone may be their own ancestor.
		if (const auto& [visitedItr, isNew] = visited.emplace(childID, !child->isDead()); !isNew)
		{
			anyoneLives = anyoneLives || visitedItr->second;
			continue;
		}
		const auto lineLives = collectDescendants(*child, ck3Characters, headIDs, visited, descendants) || !child->isDead();
		visited[childID] = lineLives;
		if (lineLives)
			descendants.emplace_back(child);
		anyoneLives = anyoneLives || lineLives;
	}
	return anyoneLives;
}

void EU5::CharacterManager::marry(Character& character, Character& spouse)
{
	// CK3 rulers may have several wives, each of whom calls him her primary spouse. EU5 knows one, and whoever has one keeps them.
	if (!character.getDetails().spouse.empty() || !spouse.getDetails().spouse.empty())
		return;
	character.getDetails().spouse = spouse.getKey();
	spouse.getDetails().spouse = character.getKey();
}

std::shared_ptr<CK3::Character> EU5::CharacterManager::getSourceCharacter(const std::string& key, const CK3::CharacterManager& ck3Characters) const
{
	const auto& character = getCharacter(key);
	if (!character || !character->getSourceID())
		return nullptr;
	return ck3Characters.getCharacter(*character->getSourceID());
}

void EU5::CharacterManager::undesignateHeirs(const std::map<std::string, std::shared_ptr<Country>>& countries,
	 const HeirSelectionLoader& heirSelectionLoader) const
{
	auto designated = 0;
	auto undesignated = 0;
	for (const auto& country: countries | std::views::values)
	{
		auto& details = country->getDetails();
		const auto& heir = getCharacter(details.heir);
		if (!heir)
			continue;
		if (const auto& heirSelection = heirSelectionLoader.getHeirSelection(details.heirSelection);
			 heirSelection && isNaturalHeir(*heir, *country, *heirSelection))
		{
			details.heir.clear();
			++undesignated;
		}
		else
			++designated;
	}
	Log(LogLevel::Info) << "<> " << undesignated << " heirs are first in line by law, " << designated << " are designated.";
}

bool EU5::CharacterManager::isNaturalHeir(const Character& heir, const Country& country, const HeirSelection& heirSelection) const
{
	const auto& ruler = country.getDetails().ruler;
	const auto isRulersChild = [&ruler](const CharacterDetails& details) {
		return details.father == ruler || details.mother == ruler;
	};
	const auto& heirDetails = heir.getDetails();
	if (!heirSelection.isHereditary() || !isRulersChild(heirDetails) || !heirSelection.isAllowed(heirDetails.female))
		return false;
	// EU5 wants an heir of the country's religion. And one who belongs to another country may not be in the running at all.
	if (heirDetails.religion != country.getDetails().religion || heirDetails.tag != country.getTag())
		return false;

	return std::ranges::none_of(characters, [&](const auto& sibling) {
		const auto& siblingDetails = sibling->getDetails();
		if (sibling->getKey() == heir.getKey() || siblingDetails.deathDate || !isRulersChild(siblingDetails))
			return false;
		if (!heirSelection.isAllowed(siblingDetails.female))
			return false;
		if (heirSelection.prefersMales() && siblingDetails.female != heirDetails.female)
			return heirDetails.female;
		if (siblingDetails.birthDate == heirDetails.birthDate) // Twins. Who knows which of them EU5 would take.
			return true;
		return heirSelection.prefersYounger() ? siblingDetails.birthDate > heirDetails.birthDate : siblingDetails.birthDate < heirDetails.birthDate;
	});
}

void EU5::CharacterManager::importRulerHistory(const std::map<std::string, std::shared_ptr<Country>>& countries,
	 CultureManager& cultureManager,
	 const mappers::TraitMapper& traitMapper,
	 const mappers::RegnalNameMapper& regnalNameMapper,
	 const RegionManager& regionManager,
	 const EU5LocalizationLoader& eu5Localizations,
	 const date& conversionDate,
	 const date& startDate)
{
	const auto yearShift = CharacterManager::yearShift(conversionDate, startDate);
	const auto before = characters.size();
	auto numberedCounter = 0;
	auto termCounter = 0;
	for (const auto& country: countries | std::views::values)
	{
		const auto& title = country->getSourceTitle();
		if (!title || !title->getHolder() || title->getHolder()->isDead())
			continue;
		auto& details = country->getDetails();
		const auto& reigns = getReigns(*title);

		// A monarch or a theocrat is numbered among the title's holders of the same first name (Erik XI). One who took a name on the
		// throne, as popes do, is numbered among those who took that name.
		const auto numbered = usesRegnalNumbers(details.governmentType);
		std::vector<std::pair<long long, std::string>> names;
		std::vector<std::string> regnalNames;
		for (const auto& holder: reigns | std::views::values)
			if (holder)
			{
				const auto& regnalName = getRegnalNameKey(*holder, regnalNameMapper, eu5Localizations);
				regnalNames.emplace_back(regnalName);
				names.emplace_back(holder->getID(), regnalName.empty() ? getFirstNameKey(*holder, eu5Localizations) : regnalName);
			}
		const auto& numbers = pickRegnalNumbers(names);
		details.regnalName = regnalNames.back(); // The current holder reigns last.
		if (numbered)
		{
			for (auto name = 0; name < static_cast<int>(names.size()); ++name)
				details.regnalNumbers[names[name].second] = std::max(details.regnalNumbers[names[name].second], numbers[name]);
			details.regnalNumber = numbers.back(); // The current holder reigns last.
			++numberedCounter;
		}

		// Everyone before them comes along as a ruler_term of their own, which ends when the next one starts or the title is destroyed.
		auto named = 0; // index into numbers and regnalNames, which skip the reigns without a holder
		for (auto reign = 0; reign + 1 < static_cast<int>(reigns.size()); ++reign)
		{
			const auto& holder = reigns[reign].second;
			if (!holder)
				continue;
			const auto number = numbers[named];
			const auto& regnalName = regnalNames[named++];
			const auto termStart = pickReignStart(reigns[reign].first, holder->getBirthDate(), yearShift, startDate);
			const auto termEnd = std::max(shiftBeforeStart(reigns[reign + 1].first, yearShift, startDate), termStart);
			// EU5 has no dates before year 1, and a term must last at least a day: of two who held the title on one day, the first has none.
			if (termStart.getYear() < 1 || termEnd == termStart)
				continue;

			RulerTerm term;
			term.character = importCharacter(*holder, *country, cultureManager, traitMapper, regionManager, eu5Localizations, yearShift, startDate, false);
			term.startDate = termStart;
			term.endDate = termEnd;
			if (numbered)
				term.regnalNumber = number;
			term.regnalName = regnalName;
			details.pastRulerTerms.emplace_back(term);
			++termCounter;
		}
	}
	Log(LogLevel::Info) << "<> " << numberedCounter << " rulers are numbered among those of their name.";
	Log(LogLevel::Info) << "<> " << termCounter << " past reigns of " << characters.size() - before << " former rulers come along.";
}

std::vector<std::pair<date, std::shared_ptr<CK3::Character>>> EU5::CharacterManager::getReigns(const CK3::Title& title)
{
	std::vector<std::pair<date, std::shared_ptr<CK3::Character>>> reigns;
	for (const auto& [theDate, holder]: title.getHolderHistory())
	{
		// The same holder twice in a row is one reign.
		if (holder && !reigns.empty() && reigns.back().second && reigns.back().second->getID() == holder->getID())
			continue;
		reigns.emplace_back(theDate, holder);
	}
	// The history usually ends with the current holder, but not when it was destroyed and created anew since.
	if (const auto& holder = title.getHolder(); holder && (reigns.empty() || !reigns.back().second || reigns.back().second->getID() != holder->getID()))
		reigns.emplace_back(title.getCreationDate(), holder);
	return reigns;
}

std::vector<int> EU5::CharacterManager::pickRegnalNumbers(const std::vector<std::pair<long long, std::string>>& reigns)
{
	std::vector<int> numbers;
	std::map<std::string, int> holdersOfName;
	std::map<long long, int> numbered;
	for (const auto& [holderID, name]: reigns)
	{
		if (const auto& numberedItr = numbered.find(holderID); numberedItr != numbered.end())
		{
			numbers.emplace_back(numberedItr->second);
			continue;
		}
		const auto number = ++holdersOfName[name];
		numbered.emplace(holderID, number);
		numbers.emplace_back(number);
	}
	return numbers;
}

bool EU5::CharacterManager::usesRegnalNumbers(const std::string& governmentType)
{
	return governmentType == "monarchy" || governmentType == "theocracy";
}

std::vector<std::shared_ptr<EU5::Character>> EU5::CharacterManager::orderParentsFirst(const std::vector<std::shared_ptr<Character>>& characters)
{
	std::map<std::string, std::shared_ptr<Character>> byKey;
	for (const auto& character: characters)
		byKey.emplace(character->getKey(), character);

	std::vector<std::shared_ptr<Character>> ordered;
	std::set<std::string> visited;
	for (const auto& character: characters)
		placeAfterParents(character, byKey, visited, ordered);
	return ordered;
}

void EU5::CharacterManager::placeAfterParents(const std::shared_ptr<Character>& character,
	 const std::map<std::string, std::shared_ptr<Character>>& byKey,
	 std::set<std::string>& visited,
	 std::vector<std::shared_ptr<Character>>& ordered)
{
	// Everyone is visited once. That also stops us on a broken save, where someone may be their own ancestor.
	if (!visited.emplace(character->getKey()).second)
		return;
	for (const auto& parentKey: {character->getDetails().father, character->getDetails().mother})
		if (const auto& parentItr = byKey.find(parentKey); parentItr != byKey.end())
			placeAfterParents(parentItr->second, byKey, visited, ordered);
	ordered.emplace_back(character);
}

std::shared_ptr<EU5::Character> EU5::CharacterManager::getCharacter(const std::string& key) const
{
	if (const auto& characterItr = std::ranges::find(characters, key, &Character::getKey); characterItr != characters.end())
		return *characterItr;
	return nullptr;
}

std::string EU5::CharacterManager::importCharacter(const CK3::Character& ck3Character,
	 const Country& country,
	 CultureManager& cultureManager,
	 const mappers::TraitMapper& traitMapper,
	 const RegionManager& regionManager,
	 const EU5LocalizationLoader& eu5Localizations,
	 const int yearShift,
	 const date& startDate,
	 const bool mayCreateCultures)
{
	if (const auto& importedItr = importedCharacters.find(ck3Character.getID()); importedItr != importedCharacters.end())
		return importedItr->second; // Already here: a ruler of two realms, an heir who is also a child, a father who ruled before.

	const auto character = std::make_shared<Character>("ck3_" + std::to_string(ck3Character.getID()));
	character->setSourceID(ck3Character.getID());
	auto& details = character->getDetails();
	const auto& countryDetails = country.getDetails();

	details.firstNameKey = getFirstNameKey(ck3Character, eu5Localizations);
	details.nicknameKey = getNicknameKey(ck3Character, eu5Localizations);
	details.female = ck3Character.isFemale();
	details.birthDate = shiftBeforeStart(ck3Character.getBirthDate(), yearShift, startDate);
	if (ck3Character.isDead() && ck3Character.getDeathDate())
		details.deathDate = shiftBeforeStart(*ck3Character.getDeathDate(), yearShift, startDate);
	details.tag = country.getTag();
	details.birthLocation = countryDetails.capital; // CK3 keeps no birthplace; EU5 wants one.

	// For the living we make the EU5 religion or culture if EU5 has none that fits. Not for former rulers: a faith only the dead
	// followed is no use in EU5, so they take the country's instead.
	if (const auto& rite = ck3Character.getRite(); rite && rite->getFaith())
		details.religion = (mayCreateCultures ? cultureManager.matchReligion(*rite->getFaith()) : cultureManager.findReligion(*rite->getFaith())).value_or("");
	if (details.religion.empty())
		details.religion = countryDetails.religion;
	if (const auto& culture = ck3Character.getCulture(); culture && !countryDetails.capital.empty())
	{
		const auto& geography = LocationManager::getGeography(countryDetails.capital, regionManager);
		details.culture = (mayCreateCultures ? cultureManager.matchCulture(*culture, details.religion, geography, country.getTag())
														 : cultureManager.findCulture(*culture, details.religion, geography, country.getTag()))
									 .value_or("");
	}
	if (details.culture.empty())
		details.culture = countryDetails.culture;

	const auto& skills = ck3Character.getSkills();
	details.adm = toAbility(skills.stewardship, skills.learning);
	details.dip = toAbility(skills.diplomacy, skills.intrigue);
	details.mil = toAbility(skills.martial, skills.prowess);

	if (const auto& house = ck3Character.getHouse())
		details.dynasty = importDynasty(*house, countryDetails.capital);

	characters.emplace_back(character);
	importedCharacters.emplace(ck3Character.getID(), character->getKey());
	return character->getKey();
}

std::string EU5::CharacterManager::importDynasty(const CK3::House& house, const std::string& home)
{
	if (const auto& importedItr = importedHouses.find(house.getID()); importedItr != importedHouses.end())
		return importedItr->second;
	if (const auto& eu5Dynasty = getEU5Dynasty(house))
	{
		if (house.getID() == playerHouseID)
		{
			Dynasty dynasty;
			dynasty.key = *eu5Dynasty;
			dynasty.sourceID = house.getID();
			dynasty.sourceCoat = house.getShownCoat();
			dynasty.vanilla = true;
			dynasties.emplace_back(dynasty);
		}
		importedHouses.emplace(house.getID(), *eu5Dynasty);
		return *eu5Dynasty;
	}
	if (house.getLocalizedNames().empty())
	{
		Log(LogLevel::Warning) << "House " << house.getID() << " has no name we could read. Its members go without a dynasty.";
		importedHouses.emplace(house.getID(), "");
		return {};
	}

	Dynasty dynasty;
	dynasty.key = "ck3_house_" + std::to_string(house.getID());
	dynasty.nameKey = dynasty.key;
	dynasty.home = home;
	dynasty.sourceID = house.getID();
	dynasty.sourceCoat = house.getShownCoat();
	localizations.emplace(dynasty.nameKey, house.getLocalizedNames());
	dynasties.emplace_back(dynasty);
	importedHouses.emplace(house.getID(), dynasty.key);
	return dynasty.key;
}

std::optional<std::string> EU5::CharacterManager::getEU5Dynasty(const CK3::House& house) const
{
	// The house a dynasty started with goes by the dynasty's name (dynn_Piast), even if renamed since. A house that branched off in
	// play is nobody EU5 knows, whatever its dynasty.
	std::string dynastyName;
	if (house.isDynastysOwn())
		dynastyName = house.getDynasty() && !house.getDynasty()->getNameKey().empty() ? house.getDynasty()->getNameKey() : house.getNameKey();
	return dynastyMapper.getEU5Dynasty(house.getKey(), dynastyName);
}

std::string EU5::CharacterManager::getFirstNameKey(const CK3::Character& ck3Character, const EU5LocalizationLoader& eu5Localizations)
{
	auto sanitized = sanitizeKey(ck3Character.getNameKey());
	if (sanitized.starts_with("name_"))
		sanitized = sanitized.substr(5);
	if (sanitized.empty())
		return "name_unknown";

	// EU5 has many of CK3's names under a key of its own (Birger is name_birger). Those need no localization from us.
	if (const auto& eu5Key = "name_" + sanitized; eu5Localizations.getTextForKey(eu5Key, "english"))
		return eu5Key;

	auto key = "ck3_name_" + sanitized;
	const auto& name = ck3Character.getName();
	// Two names that sanitize alike (Ælfgifu, Ëlfgifu) must not share a key.
	if (const auto& existing = localizations.find(key); existing != localizations.end() && existing->second.at("english") != name)
		key += "_" + std::to_string(ck3Character.getID());
	localizations[key]["english"] = name;
	return key;
}

std::string EU5::CharacterManager::getRegnalNameKey(const CK3::Character& ck3Character,
	 const mappers::RegnalNameMapper& regnalNameMapper,
	 const EU5LocalizationLoader& eu5Localizations)
{
	const auto& ck3Key = ck3Character.getRegnalNameKey();
	if (ck3Key.empty())
		return {};

	// Hadrianus_regnal is EU5's name_adrian; Sixtus is name_sixtus as it is.
	if (const auto& eu5Key = regnalNameMapper.getEU5RegnalName(ck3Key); eu5Key)
		return *eu5Key;
	auto sanitized = sanitizeKey(ck3Key);
	if (sanitized.ends_with("_regnal"))
		sanitized = sanitized.substr(0, sanitized.size() - 7);
	if (sanitized.empty())
		return {};
	if (const auto& eu5Key = "name_" + sanitized; eu5Localizations.getTextForKey(eu5Key, "english"))
		return eu5Key;

	// A name EU5 doesn't have (Taizu, al-Mansur) keeps CK3's text, in every language CK3 has it in. With no text at all there is no
	// regnal name, and the ruler goes by their first name.
	if (ck3Character.getRegnalNames().empty())
		return {};
	const auto& key = "ck3_regnal_" + sanitized;
	localizations[key] = ck3Character.getRegnalNames();
	return key;
}

std::string EU5::CharacterManager::getNicknameKey(const CK3::Character& ck3Character, const EU5LocalizationLoader& eu5Localizations)
{
	const auto& ck3Key = ck3Character.getNicknameKey();
	if (ck3Key.empty())
		return {};

	// EU5 knows some by CK3's own key (nick_the_great), and some by another (nick_the_old is the_old).
	if (eu5Localizations.getTextForKey(ck3Key, "english"))
		return ck3Key;
	if (const auto& eu5Key = nicknameMapper.getEU5Nickname(ck3Key); eu5Key)
		return *eu5Key;

	// The rest keep CK3's words: in all of CK3's languages if it has fixed ones, or as the save wrote them for this one person.
	if (!ck3Character.getNicknames().empty())
	{
		auto key = "ck3_" + sanitizeKey(ck3Key);
		localizations[key] = ck3Character.getNicknames();
		return key;
	}
	if (!ck3Character.getNicknameText().empty())
	{
		auto key = "ck3_nickname_" + std::to_string(ck3Character.getID());
		localizations[key]["english"] = ck3Character.getNicknameText();
		return key;
	}
	return {};
}

int EU5::CharacterManager::toAbility(const int mainSkill, const int helpingSkill)
{
	const auto ability = std::lround((mainSkill + helpingSkill / 2.0) * 4.0);
	return static_cast<int>(std::clamp(ability, 0L, 100L));
}

date EU5::CharacterManager::pickReignStart(const date& titleDate, const date& birthDate, const int yearShift, const date& startDate)
{
	// The reign moves by as many years as the birthday does, so the ruler is as long on the throne as in the save. It can't begin
	// before the ruler was born, nor on the start date or after it: EU5 would take that for a reign yet to come.
	return std::max(shiftBeforeStart(titleDate, yearShift, startDate), shiftBeforeStart(birthDate, yearShift, startDate));
}

int EU5::CharacterManager::rulerTraitSlots(const date& reignStart, const date& now)
{
	// The years are EU5's defines: NCharacter's YEARS_OF_RULING_FIRST_TRAIT, _SECOND_TRAIT and _THIRD_TRAIT.
	const auto years = now.diffInYears(reignStart);
	if (years < 1)
		return 0;
	if (years < 10)
		return 1;
	if (years < 25)
		return 2;
	return 3;
}

int EU5::CharacterManager::yearShift(const date& conversionDate, const date& startDate)
{
	return startDate.getYear() - conversionDate.getYear();
}

date EU5::CharacterManager::shiftBeforeStart(const date& theDate, const int years, const date& startDate)
{
	auto latest = startDate;
	latest.ChangeByDays(-1);
	return std::min(shiftDate(theDate, years), latest);
}

date EU5::CharacterManager::shiftDate(const date& theDate, const int years)
{
	if (years == 0)
		return theDate;
	auto day = theDate.getDay();
	if (theDate.getMonth() == 2 && day == 29)
		day = 28; // The year it moves to may have no February 29th.
	return date(theDate.getYear() + years, theDate.getMonth(), day);
}

std::string EU5::CharacterManager::sanitizeKey(const std::string& text)
{
	std::string key;
	for (const auto character: text)
	{
		if (character >= 'A' && character <= 'Z')
			key += static_cast<char>(character - 'A' + 'a');
		else if ((character >= 'a' && character <= 'z') || (character >= '0' && character <= '9'))
			key += character;
		else if (!key.empty() && key.back() != '_')
			key += '_';
	}
	while (!key.empty() && key.back() == '_')
		key.pop_back();
	return key;
}
