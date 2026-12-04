#include "VanillaSetupLoader.h"
#include "CommonFunctions.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <algorithm>
#include <fstream>
#include <functional>
#include <ranges>
#include <sstream>

namespace
{
using EntryHandler = std::function<void(const std::string&, std::istream&)>;

void parseEntries(std::istream& theStream, const EntryHandler& handler)
{
	commonItems::parser entryParser;
	entryParser.registerRegex(commonItems::catchallRegex, handler);
	entryParser.parseStream(theStream);
}

// manager = { entry = { ... } entry = { ... } } - most setup files look like this, under different names.
void parseManager(std::istream& theStream, const std::string& managerKey, const EntryHandler& handler)
{
	parseEntries(theStream, [&managerKey, &handler](const std::string& key, std::istream& managerStream) {
		if (key != managerKey)
		{
			commonItems::ignoreItem(key, managerStream);
			return;
		}
		parseEntries(managerStream, handler);
	});
}

std::optional<EU5::VanillaBlock> readBlock(const std::string& what, const std::string& key, std::istream& theStream)
{
	EU5::VanillaBlock block(theStream);
	if (block.foundScalar())
	{
		Log(LogLevel::Warning) << "Vanilla " << what << " " << key << " is not a block (" << *block.getScalar() << "). Ignoring.";
		return std::nullopt;
	}
	return block;
}
} // namespace

void EU5::VanillaSetupLoader::loadVanillaSetup(const commonItems::ModFilesystem& modFS, const std::string& setupFolder)
{
	Log(LogLevel::Info) << "-> Loading vanilla setup from " << setupFolder << ".";
	loadFile(modFS, setupFolder, "10_countries.txt", &VanillaSetupLoader::loadCountries);
	loadFile(modFS, setupFolder, "05_characters.txt", &VanillaSetupLoader::loadCharacters);
	loadFile(modFS, setupFolder, "06_pops.txt", &VanillaSetupLoader::loadPops);
	loadFile(modFS, setupFolder, "07_cities_and_buildings.txt", &VanillaSetupLoader::loadCitiesAndBuildings);
	loadFile(modFS, setupFolder, "12_diplomacy.txt", &VanillaSetupLoader::loadDiplomacy);
	loadFile(modFS, setupFolder, "13_religion.txt", &VanillaSetupLoader::loadReligiousBuildings);
	loadFile(modFS, setupFolder, "15_international_organizations.txt", &VanillaSetupLoader::loadInternationalOrganizations);
	loadFile(modFS, setupFolder, "23_colonies.txt", &VanillaSetupLoader::loadColonies);
	loadFile(modFS, setupFolder, "27_armies.txt", &VanillaSetupLoader::loadArmies);
	loadFile(modFS, setupFolder, "14_development.txt", &VanillaSetupLoader::loadDevelopment);

	Log(LogLevel::Info) << "<> Vanilla setup has " << countries.size() << " countries, " << characters.size() << " characters, " << pops.size()
							  << " populated locations, " << buildings.size() << " buildings, " << diplomacy.size() << " diplomatic relations and "
							  << internationalOrganizations.size() << " international organizations.";
}

void EU5::VanillaSetupLoader::loadFile(const commonItems::ModFilesystem& modFS,
	 const std::string& setupFolder,
	 const std::string& fileName,
	 void (VanillaSetupLoader::*loader)(std::istream&))
{
	const auto& file = modFS.GetActualFileLocation(setupFolder + "/" + fileName);
	if (!file)
	{
		Log(LogLevel::Warning) << "There is no " << setupFolder << "/" << fileName << ". Vanilla will have none of what it should say.";
		return;
	}
	std::ifstream fileStream(*file);
	if (!fileStream.is_open())
	{
		Log(LogLevel::Warning) << "Could not open " << file->string() << ". Vanilla will have none of what it should say.";
		return;
	}
	commonItems::absorbBOM(fileStream);
	(this->*loader)(fileStream);
}

void EU5::VanillaSetupLoader::loadCountries(std::istream& theStream)
{
	// countries = { countries = { SWE = { ... } } }. Yes, twice.
	parseManager(theStream, "countries", [this](const std::string& key, std::istream& outerStream) {
		if (key != "countries")
		{
			commonItems::ignoreItem(key, outerStream);
			return;
		}
		parseEntries(outerStream, [this](const std::string& tag, std::istream& countryStream) {
			VanillaCountry country(countryStream);
			if (country.foundScalar())
			{
				Log(LogLevel::Warning) << "Vanilla country " << tag << " is not a block (" << *country.getScalar() << "). Ignoring.";
				return;
			}
			countries[tag] = country;
		});
	});
}

void EU5::VanillaSetupLoader::loadCharacters(std::istream& theStream)
{
	parseManager(theStream, "character_db", [this](const std::string& key, std::istream& characterStream) {
		if (const auto& block = readBlock("character", key, characterStream); block)
			characters.emplace_back(key, *block);
	});
}

void EU5::VanillaSetupLoader::loadPops(std::istream& theStream)
{
	parseManager(theStream, "locations", [this](const std::string& location, std::istream& popStream) {
		if (const auto& block = readBlock("pops for", location, popStream); block)
			pops[location] = *block;
	});
}

void EU5::VanillaSetupLoader::loadCitiesAndBuildings(std::istream& theStream)
{
	parseEntries(theStream, [this](const std::string& key, std::istream& managerStream) {
		if (key == "locations")
			parseEntries(managerStream, [this](const std::string& location, std::istream& locationStream) {
				if (const auto& block = readBlock("location setup for", location, locationStream); block)
					locationSetups[location] = *block;
			});
		else if (key == "building_manager")
			parseEntries(managerStream, [this](const std::string& buildingType, std::istream& buildingStream) {
				if (const auto& block = readBlock("building", buildingType, buildingStream); block)
					buildings.emplace_back(buildingType, *block);
			});
		else
			commonItems::ignoreItem(key, managerStream);
	});
}

void EU5::VanillaSetupLoader::loadReligiousBuildings(std::istream& theStream)
{
	parseManager(theStream, "building_manager", [this](const std::string& buildingType, std::istream& buildingStream) {
		if (const auto& block = readBlock("building", buildingType, buildingStream); block)
			religiousBuildings.emplace_back(buildingType, *block);
	});
}

void EU5::VanillaSetupLoader::loadDiplomacy(std::istream& theStream)
{
	parseManager(theStream, "diplomacy_manager", [this](const std::string& relationType, std::istream& relationStream) {
		if (const auto& block = readBlock("diplomatic relation", relationType, relationStream); block)
			diplomacy.emplace_back(relationType, *block);
	});
}

void EU5::VanillaSetupLoader::loadInternationalOrganizations(std::istream& theStream)
{
	parseManager(theStream, "international_organization_manager", [this](const std::string& key, std::istream& organizationStream) {
		if (const auto& block = readBlock("international organization", key, organizationStream); block)
			internationalOrganizations.emplace_back(*block);
	});
}

void EU5::VanillaSetupLoader::loadColonies(std::istream& theStream)
{
	parseManager(theStream, "colony_manager", [this](const std::string& province, std::istream& colonyStream) {
		if (const auto& block = readBlock("colony claim on", province, colonyStream); block)
			colonies.emplace_back(province, *block);
	});
}

void EU5::VanillaSetupLoader::loadArmies(std::istream& theStream)
{
	parseManager(theStream, "unit_manager", [this](const std::string& unitType, std::istream& unitStream) {
		if (const auto& block = readBlock("unit", unitType, unitStream); block)
			armies.emplace_back(unitType, *block);
	});
}

std::set<std::string> EU5::VanillaSetupLoader::filterSetup(const std::set<std::string>& convertedLocations, const std::set<std::string>& reservedTags)
{
	Log(LogLevel::Info) << "-> Cutting CK3's lands out of the vanilla setup.";

	// Countries first. Whoever had land and has nothing left outside CK3's map is gone, and so is whoever's tag a CK3 realm takes.
	std::set<std::string> keptTags;
	for (auto countryItr = countries.begin(); countryItr != countries.end();)
	{
		auto& [tag, country] = *countryItr;
		const auto hadLocations = country.hasLocations(); // Some never had any: mercenaries, banks and such. Those stay.
		country.removeLocations(convertedLocations);
		if (reservedTags.contains(tag) || (hadLocations && !country.hasLocations()))
			countryItr = countries.erase(countryItr);
		else
		{
			keptTags.emplace(tag);
			++countryItr;
		}
	}

	// Characters follow their countries. The dead go with them too; family ties into the void we cut.
	std::set<std::string> droppedCharacters;
	std::erase_if(characters, [&keptTags, &droppedCharacters](const auto& character) {
		const auto& tag = character.second.getValue("tag");
		if (tag && keptTags.contains(*tag))
			return false;
		droppedCharacters.emplace(character.first);
		return true;
	});
	for (auto& character: characters | std::views::values)
		for (const auto& relation: {"father", "mother", "spouse"})
			for (const auto& relative: character.getValues(relation))
				if (droppedCharacters.contains(relative))
					character.removeItemsWithValue(relation, relative);

	// Locations CK3 took over get their pops and towns from CK3.
	std::erase_if(pops, [&convertedLocations](const auto& pop) {
		return convertedLocations.contains(pop.first);
	});
	std::erase_if(locationSetups, [&convertedLocations](const auto& locationSetup) {
		return convertedLocations.contains(locationSetup.first);
	});

	// Buildings, colonies and armies need both their country and their place.
	const auto belongsToKept = [&keptTags, &convertedLocations](const VanillaBlock& block, const std::string& tagKey) {
		const auto& tag = block.getValue(tagKey);
		if (!tag || !keptTags.contains(*tag))
			return false;
		const auto& location = block.getValue("location");
		return !location || !convertedLocations.contains(*location);
	};
	std::erase_if(buildings, [&belongsToKept](const auto& building) {
		return !belongsToKept(building.second, "tag");
	});
	std::erase_if(religiousBuildings, [&belongsToKept](const auto& building) {
		return !belongsToKept(building.second, "tag");
	});
	std::erase_if(colonies, [&belongsToKept](const auto& colony) {
		return !belongsToKept(colony.second, "tag");
	});
	std::erase_if(armies, [&belongsToKept](const auto& army) {
		return !belongsToKept(army.second, "country");
	});

	// Relations need both sides.
	std::erase_if(diplomacy, [&keptTags](const auto& relation) {
		const auto& first = relation.second.getValue("first");
		const auto& second = relation.second.getValue("second");
		return !first || !second || !keptTags.contains(*first) || !keptTags.contains(*second);
	});

	// Organizations we keep only if all of their members and their leader are still around. Half an organization is worse than none,
	// and the ones that matter in CK3's lands (HRE, the Church, the Middle Kingdom) we build ourselves anyway.
	std::erase_if(internationalOrganizations, [&keptTags](const VanillaBlock& organization) {
		std::set<std::string> members;
		for (const auto& [key, raw]: organization.getItems())
			if (key == "members")
			{
				std::stringstream membersStream(raw);
				for (const auto& member: commonItems::getStrings(membersStream))
					members.emplace(member);
			}
		if (const auto& leader = organization.getValue("leader"); leader)
			members.emplace(*leader);
		return std::ranges::any_of(members, [&keptTags](const std::string& member) {
			return !keptTags.contains(member);
		});
	});

	Log(LogLevel::Info) << "<> " << countries.size() << " vanilla countries, " << characters.size() << " characters, " << pops.size()
							  << " populated locations and " << internationalOrganizations.size() << " international organizations remain outside CK3's map.";
	return keptTags;
}

void EU5::VanillaSetupLoader::loadDevelopment(std::istream& theStream)
{
	parseEntries(theStream, [this](const std::string& key, std::istream& developmentStream) {
		if (key != "development")
		{
			commonItems::ignoreItem(key, developmentStream);
			return;
		}
		if (const auto& block = readBlock("development", key, developmentStream); block)
			development = *block;
	});
}
