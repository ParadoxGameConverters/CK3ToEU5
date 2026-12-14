#include "CK3CharacterManager.h"
#include "CK3LocalizationLoader/CK3LocalizationLoader.h"
#include "CK3TraitLoader/CK3TraitLoader.h"
#include "CommonRegexes.h"
#include "CultureManager/CK3CultureManager.h"
#include "DynastyManager/CK3DynastyManager.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "ReligionManager/CK3ReligionManager.h"
#include "TitleManager/TitleManager.h"
#include <ranges>

void CK3::CharacterManager::loadCharacters(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::CharacterManager::registerKeys()
{
	registerRegex(commonItems::integerRegex, [this](const std::string& characterID, std::istream& theStream) {
		const auto newCharacter = std::make_shared<Character>(theStream, std::stoll(characterID));
		if (newCharacter->foundScalar())
			return; // 12345=none, someone pruned.
		characters[newCharacter->getID()] = newCharacter;
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::shared_ptr<CK3::Character> CK3::CharacterManager::getCharacter(const long long theID) const
{
	if (const auto& characterItr = characters.find(theID); characterItr != characters.end())
		return characterItr->second;
	return nullptr;
}

void CK3::CharacterManager::linkCultures(const CultureManager& cultureManager) const
{
	auto counter = 0;
	for (const auto& character: characters | std::views::values)
	{
		if (!character->getCultureID())
			continue; // We'll sideload it from the house head later.
		if (const auto& culture = cultureManager.getCulture(*character->getCultureID()); culture)
		{
			character->setCulture(culture);
			++counter;
		}
		else
		{
			Log(LogLevel::Warning) << "Character " << character->getID() << " has culture " << *character->getCultureID() << " which has no definition!";
			character->resetCultureID();
		}
	}
	Log(LogLevel::Info) << "<> " << counter << " characters got their cultures.";
}

void CK3::CharacterManager::linkRites(const ReligionManager& religionManager) const
{
	auto counter = 0;
	for (const auto& character: characters | std::views::values)
	{
		if (!character->getRiteID())
			continue;
		if (const auto& rite = religionManager.getRite(*character->getRiteID()); rite)
		{
			character->setRite(rite);
			++counter;
		}
		else
		{
			Log(LogLevel::Warning) << "Character " << character->getID() << " has rite " << *character->getRiteID() << " which has no definition!";
			character->resetRiteID();
		}
	}
	Log(LogLevel::Info) << "<> " << counter << " characters got their rites.";
}

void CK3::CharacterManager::linkHouses(const DynastyManager& dynastyManager) const
{
	auto counter = 0;
	auto missingCulture = 0;
	auto missingRite = 0;
	for (const auto& character: characters | std::views::values)
	{
		if (!character->getHouseID())
			continue; // Lowborn.
		const auto& house = dynastyManager.getHouse(*character->getHouseID());
		if (!house)
		{
			// A house missing from the save costs the character a dynasty name. Everything else about them still converts.
			Log(LogLevel::Warning) << "Character " << character->getID() << " has house " << *character->getHouseID() << " which has no definition!";
			character->resetHouseID();
			continue;
		}
		character->setHouse(house);
		++counter;

		// Those without a culture or rite of their own get them from the house head.
		const auto& head = house->getHead();
		if (!character->getCulture())
		{
			if (head && head->getCulture())
				character->setCulture(head->getCulture());
			else
				++missingCulture;
		}
		if (!character->getRite())
		{
			if (head && head->getRite())
				character->setRite(head->getRite());
			else
				++missingRite;
		}
	}
	Log(LogLevel::Info) << "<> " << counter << " characters got their houses, " << missingCulture << " are missing culture, " << missingRite
							  << " are missing rite.";
}

void CK3::CharacterManager::linkTitles(const TitleManager& titleManager) const
{
	auto capitalCounter = 0;
	auto titleCounter = 0;
	for (const auto& character: characters | std::views::values)
	{
		const auto& domain = character->getDomain();
		if (!domain)
			continue;
		if (domain->getRealmCapitalID())
		{
			if (const auto& capital = titleManager.getTitleByID(*domain->getRealmCapitalID()); capital)
			{
				domain->setRealmCapital(capital);
				++capitalCounter;
			}
			else
				Log(LogLevel::Warning) << "Character " << character->getID() << " has capital " << *domain->getRealmCapitalID() << " which has no definition!";
		}
		std::vector<std::shared_ptr<Title>> titles;
		for (const auto titleID: domain->getDomainIDs())
		{
			if (const auto& title = titleManager.getTitleByID(titleID); title)
			{
				titles.emplace_back(title);
				++titleCounter;
			}
			else // A title missing from the save: the domain goes on without it.
				Log(LogLevel::Warning) << "Character " << character->getID() << " owns title " << titleID << " which has no definition! Dropping it.";
		}
		domain->setDomain(titles);
	}
	Log(LogLevel::Info) << "<> " << capitalCounter << " capitals and " << titleCounter << " domain titles linked.";
}

void CK3::CharacterManager::linkCharacters() const
{
	auto employerCounter = 0;
	auto spouseCounter = 0;
	auto suzerainCounter = 0;
	for (const auto& character: characters | std::views::values)
	{
		if (character->getSpouseID())
		{
			if (const auto& spouse = getCharacter(*character->getSpouseID()); spouse)
			{
				character->setSpouse(spouse);
				++spouseCounter;
			}
			else
				character->resetSpouseID(); // The save pruned the spouse, so the character counts as unmarried.
		}
		if (character->getEmployerID())
		{
			if (const auto& employer = getCharacter(*character->getEmployerID()); employer)
			{
				character->setEmployer(employer);
				++employerCounter;
			}
			else
				character->resetEmployerID();
		}
		if (character->getSuzerainID())
		{
			if (const auto& suzerain = getCharacter(*character->getSuzerainID()); suzerain)
			{
				character->setSuzerain(suzerain);
				++suzerainCounter;
			}
			else
				character->resetSuzerainID();
		}
	}
	Log(LogLevel::Info) << "<> " << spouseCounter << " spouses, " << employerCounter << " employers, " << suzerainCounter << " suzerains linked.";
}

void CK3::CharacterManager::linkTraits(const std::vector<std::string>& traitsLookup, const TraitLoader& traitLoader) const
{
	// The save's traits_lookup is authoritative: character traits are 0-based indices into it.
	// Only if it's missing do we fall back to counting traits in CK3 files, which breaks the moment a mod adds one.
	if (traitsLookup.empty())
		Log(LogLevel::Warning) << "Save has no traits_lookup! Falling back to trait order in CK3 files.";
	auto counter = 0;
	auto missing = 0;
	for (const auto& character: characters | std::views::values)
	{
		std::set<std::string> traits;
		for (const auto traitID: character->getTraitIDs())
		{
			if (!traitsLookup.empty())
			{
				if (traitID >= 0 && static_cast<size_t>(traitID) < traitsLookup.size())
					traits.insert(traitsLookup[traitID]);
				else
					++missing;
			}
			else if (const auto& trait = traitLoader.getTraitForID(traitID); trait)
				traits.insert(*trait);
			else
				++missing;
		}
		counter += static_cast<int>(traits.size());
		character->setTraits(traits);
	}
	if (missing > 0)
		Log(LogLevel::Warning) << missing << " character traits could not be identified.";
	Log(LogLevel::Info) << "<> " << counter << " traits observed.";
}

void CK3::CharacterManager::localizeNames(const LocalizationLoader& localizationLoader) const
{
	// first_name is a key. We keep the english text only; a hundred thousand people in nine languages is a bit much.
	auto counter = 0;
	auto nicknameCounter = 0;
	for (const auto& character: characters | std::views::values)
	{
		// Nicknames are few, so they get every language. Those built on the fly ("the [CHARACTER...]") don't; the save's text does.
		if (!character->getNicknameKey().empty())
			if (const auto& nicknames = localizationLoader.getLocalizedNames(character->getNicknameKey());
				 nicknames && nicknames->contains("english") && !nicknames->at("english").contains('['))
			{
				character->setNicknames(*nicknames);
				++nicknameCounter;
			}

		if (character->getNameKey().empty())
			continue;
		if (const auto& name = localizationLoader.getLocalizedName(character->getNameKey(), "english"); name)
		{
			character->setName(*name);
			++counter;
		}
	}
	Log(LogLevel::Info) << "<> " << counter << " character names and " << nicknameCounter << " nicknames localized.";
}

void CK3::CharacterManager::localizeRegnalNames(const LocalizationLoader& localizationLoader) const
{
	// Regnal names are few, popes and emperors, so they get every language: Hadrianus_regnal is Adrien in french.
	auto counter = 0;
	for (const auto& character: characters | std::views::values)
	{
		if (character->getRegnalNameKey().empty())
			continue;
		if (const auto& names = localizationLoader.getLocalizedNames(character->getRegnalNameKey()); names && names->contains("english"))
		{
			character->setRegnalNames(*names);
			++counter;
		}
	}
	Log(LogLevel::Info) << "<> " << counter << " regnal names localized.";
}
