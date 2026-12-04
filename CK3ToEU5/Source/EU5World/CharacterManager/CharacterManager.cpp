#include "CharacterManager.h"
#include "CharacterManager/CK3Character.h"
#include "CountryManager/EU5Country.h"
#include "CultureManager/CK3Culture.h"
#include "DynastyManager/CK3House.h"
#include "LocationManager/LocationManager.h"
#include "Log.h"
#include "ReligionManager/CK3Faith.h"
#include "ReligionManager/CK3Rite.h"
#include "TitleManager/Title.h"
#include <algorithm>
#include <cmath>

void EU5::CharacterManager::importRulers(const std::map<std::string, std::shared_ptr<Country>>& countries,
	 const mappers::CultureMapper& cultureMapper,
	 const mappers::ReligionMapper& religionMapper,
	 const mappers::TraitMapper& traitMapper,
	 const RegionManager& regionManager,
	 const EU5LocalizationLoader& eu5Localizations,
	 const date& conversionDate,
	 const date& startDate)
{
	Log(LogLevel::Info) << "-> Bringing the rulers along.";
	const auto yearShift = std::max(startDate.getYear() - conversionDate.getYear(), 0);
	if (yearShift > 0)
		Log(LogLevel::Info) << "<> The game starts " << yearShift << " years after the save. Birthdays move with it.";

	for (const auto& [tag, country]: countries)
	{
		const auto& title = country->getSourceTitle();
		if (!title)
			continue;
		auto& details = country->getDetails();
		const auto& ruler = title->getHolder();
		if (!ruler || ruler->isDead())
			continue;
		details.ruler = importCharacter(*ruler, *country, cultureMapper, religionMapper, traitMapper, regionManager, eu5Localizations, yearShift);

		if (const auto& spouse = ruler->getSpouse(); spouse && !spouse->isDead())
		{
			details.consort = importCharacter(*spouse, *country, cultureMapper, religionMapper, traitMapper, regionManager, eu5Localizations, yearShift);
			// Both ways, or EU5 has a married ruler with an unmarried consort.
			for (const auto& character: characters)
				if (character->getKey() == details.ruler)
					character->getDetails().spouse = details.consort;
				else if (character->getKey() == details.consort)
					character->getDetails().spouse = details.ruler;
		}

		for (const auto& heir: title->getHeirs())
			if (heir && !heir->isDead() && heir->getID() != ruler->getID())
			{
				details.heir = importCharacter(*heir, *country, cultureMapper, religionMapper, traitMapper, regionManager, eu5Localizations, yearShift);
				break;
			}
	}
	Log(LogLevel::Info) << "<> " << characters.size() << " characters of " << dynasties.size() << " dynasties come along.";
}

std::string EU5::CharacterManager::importCharacter(const CK3::Character& ck3Character,
	 const Country& country,
	 const mappers::CultureMapper& cultureMapper,
	 const mappers::ReligionMapper& religionMapper,
	 const mappers::TraitMapper& traitMapper,
	 const RegionManager& regionManager,
	 const EU5LocalizationLoader& eu5Localizations,
	 const int yearShift)
{
	if (const auto& importedItr = importedCharacters.find(ck3Character.getID()); importedItr != importedCharacters.end())
		return importedItr->second; // One man ruling two realms is one man.

	const auto character = std::make_shared<Character>("ck3_" + std::to_string(ck3Character.getID()));
	character->setSourceID(ck3Character.getID());
	auto& details = character->getDetails();
	const auto& countryDetails = country.getDetails();

	details.firstNameKey = getFirstNameKey(ck3Character, eu5Localizations);
	details.female = ck3Character.isFemale();
	details.birthDate = shiftDate(ck3Character.getBirthDate(), yearShift);
	details.tag = country.getTag();

	if (const auto& rite = ck3Character.getRite(); rite && rite->getFaith())
		details.religion = religionMapper.getEU5Religion(rite->getFaith()->getName(), rite->getFaith()->getReligiousHeadName()).value_or("");
	if (details.religion.empty())
		details.religion = countryDetails.religion;
	if (const auto& culture = ck3Character.getCulture(); culture && !countryDetails.capital.empty())
		details.culture =
			 cultureMapper
				  .cultureMatch(culture->getName(), details.religion, LocationManager::getGeography(countryDetails.capital, regionManager), country.getTag())
				  .value_or("");
	if (details.culture.empty())
		details.culture = countryDetails.culture;

	const auto& skills = ck3Character.getSkills();
	details.adm = toAbility(skills.stewardship, skills.learning);
	details.dip = toAbility(skills.diplomacy, skills.intrigue);
	details.mil = toAbility(skills.martial, skills.prowess);
	details.rulerTraits = traitMapper.getEU5Traits("ruler", ck3Character.getTraits(), 3);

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
	localizations.emplace(dynasty.nameKey, house.getLocalizedNames());
	dynasties.emplace_back(dynasty);
	importedHouses.emplace(house.getID(), dynasty.key);
	return dynasty.key;
}

std::string EU5::CharacterManager::getFirstNameKey(const CK3::Character& ck3Character, const EU5LocalizationLoader& eu5Localizations)
{
	auto sanitized = sanitizeKey(ck3Character.getNameKey());
	if (sanitized.starts_with("name_"))
		sanitized = sanitized.substr(5);
	if (sanitized.empty())
		return "name_unknown";

	// CK3's Birger is EU5's name_birger, as often as not.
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

int EU5::CharacterManager::toAbility(const int mainSkill, const int helpingSkill)
{
	const auto ability = std::lround((mainSkill + helpingSkill / 2.0) * 4.0);
	return static_cast<int>(std::clamp(ability, 0L, 100L));
}

date EU5::CharacterManager::shiftDate(const date& theDate, const int years)
{
	if (years == 0)
		return theDate;
	auto day = theDate.getDay();
	if (theDate.getMonth() == 2 && day == 29)
		day = 28; // Leap days don't move well.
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
