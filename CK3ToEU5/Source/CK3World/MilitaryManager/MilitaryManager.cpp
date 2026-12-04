#include "MilitaryManager.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <ranges>

namespace
{
// Reads one block's scalar fields we care about, ignoring the rest. "none" entries end up with nothing set.
struct Fields
{
	std::optional<long long> owner;
	std::optional<long long> army;
	std::optional<long long> unit;
	std::optional<long long> character;
	std::optional<int> current;
};

Fields readFields(std::istream& theStream)
{
	Fields fields;
	commonItems::parser cachedParser;
	cachedParser.registerKeyword("current", [&fields](std::istream& stream) {
		fields.current = commonItems::getInt(stream);
	});
	cachedParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	commonItems::parser fieldParser;
	fieldParser.registerKeyword("owner", [&fields](std::istream& stream) {
		fields.owner = commonItems::getLlong(stream);
	});
	fieldParser.registerKeyword("army", [&fields](std::istream& stream) {
		fields.army = commonItems::getLlong(stream);
	});
	fieldParser.registerKeyword("unit", [&fields](std::istream& stream) {
		fields.unit = commonItems::getLlong(stream);
	});
	fieldParser.registerKeyword("character", [&fields](std::istream& stream) {
		fields.character = commonItems::getLlong(stream);
	});
	fieldParser.registerKeyword("cached", [&cachedParser](std::istream& stream) {
		cachedParser.parseStream(stream);
	});
	fieldParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
	fieldParser.parseStream(theStream);
	return fields;
}
} // namespace

void CK3::MilitaryManager::loadUnits(std::istream& theStream)
{
	commonItems::parser unitsParser;
	unitsParser.registerRegex(commonItems::integerRegex, [this](const std::string& unitID, std::istream& stream) {
		if (const auto& fields = readFields(stream); fields.owner)
			unitOwners.emplace(std::stoll(unitID), *fields.owner);
	});
	unitsParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
	unitsParser.parseStream(theStream);
	Log(LogLevel::Info) << "<> " << unitOwners.size() << " units on the map.";
}

void CK3::MilitaryManager::loadArmies(std::istream& theStream)
{
	commonItems::parser regimentsParser;
	regimentsParser.registerRegex(commonItems::integerRegex, [this](const std::string& unused, std::istream& stream) {
		if (const auto& fields = readFields(stream); fields.army && fields.current && *fields.current > 0)
			armyMen[*fields.army] += *fields.current;
	});
	regimentsParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	commonItems::parser armiesParser;
	armiesParser.registerRegex(commonItems::integerRegex, [this](const std::string& armyID, std::istream& stream) {
		if (const auto& fields = readFields(stream); fields.unit)
			armyUnits.emplace(std::stoll(armyID), *fields.unit);
	});
	armiesParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	commonItems::parser sectionParser;
	sectionParser.registerKeyword("army_regiments", [&regimentsParser](std::istream& stream) {
		regimentsParser.parseStream(stream);
	});
	sectionParser.registerKeyword("armies", [&armiesParser](std::istream& stream) {
		armiesParser.parseStream(stream);
	});
	sectionParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
	sectionParser.parseStream(theStream);
	Log(LogLevel::Info) << "<> " << armyUnits.size() << " armies raised.";
}

void CK3::MilitaryManager::loadWars(std::istream& theStream)
{
	commonItems::parser sideParser;
	sideParser.registerKeyword("participants", [this](std::istream& stream) {
		for (const auto& blob: commonItems::blobList(stream).getBlobs())
		{
			std::stringstream blobStream(blob);
			if (const auto& fields = readFields(blobStream); fields.character)
				belligerents.emplace(*fields.character);
		}
	});
	sideParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	commonItems::parser warParser;
	warParser.registerRegex("attacker|defender", [&sideParser](const std::string& unused, std::istream& stream) {
		sideParser.parseStream(stream);
	});
	warParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	commonItems::parser activeWarsParser;
	activeWarsParser.registerRegex(commonItems::integerRegex, [&warParser](const std::string& unused, std::istream& stream) {
		warParser.parseStream(stream); // "none" is a scalar and yields nothing.
	});
	activeWarsParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	commonItems::parser sectionParser;
	sectionParser.registerKeyword("active_wars", [&activeWarsParser](std::istream& stream) {
		activeWarsParser.parseStream(stream);
	});
	sectionParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
	sectionParser.parseStream(theStream);
	Log(LogLevel::Info) << "<> " << belligerents.size() << " characters at war.";
}

int CK3::MilitaryManager::getRaisedMen(const long long characterID) const
{
	auto men = 0;
	for (const auto& [armyID, unitID]: armyUnits)
	{
		const auto& ownerItr = unitOwners.find(unitID);
		if (ownerItr == unitOwners.end() || ownerItr->second != characterID)
			continue;
		if (const auto& menItr = armyMen.find(armyID); menItr != armyMen.end())
			men += menItr->second;
	}
	return men;
}
