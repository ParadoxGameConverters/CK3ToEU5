#include "BuildingTypeLoader.h"
#include "BuildingType.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void EU5::BuildingTypeLoader::loadBuildingTypes(const commonItems::ModFilesystem& modFS)
{
	registerKeys();
	for (const auto& file: modFS.GetAllFilesInFolder("in_game/common/building_types"))
	{
		if (file.extension() != ".txt")
			continue;
		parseFile(file);
	}
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << forbiddenRanks.size() << " building types loaded.";
}

void EU5::BuildingTypeLoader::loadBuildingTypes(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::BuildingTypeLoader::registerKeys()
{
	registerRegex("@.*", commonItems::ignoreItem); // a script variable, not a building
	registerRegex(commonItems::catchallRegex, [this](const std::string& building, std::istream& theStream) {
		const BuildingType buildingType(theStream);
		// A later file redefining a building replaces it, as in the game.
		forbiddenRanks[building] = buildingType.getForbiddenRanks();
		potentials[building] = buildingType.getLocationPotential();
	});
}

bool EU5::BuildingTypeLoader::isRuledOut(const std::string& building, const LocationFacts& facts) const
{
	const auto& potentialItr = potentials.find(building);
	if (potentialItr == potentials.end())
		return false;
	const auto& answer = LocationPotential::evaluate(potentialItr->second, facts);
	return answer && !*answer;
}

bool EU5::BuildingTypeLoader::isAllowed(const std::string& building, const std::string& rank) const
{
	const auto& buildingItr = forbiddenRanks.find(building);
	if (buildingItr == forbiddenRanks.end())
		return false;
	return !buildingItr->second.contains(rank.empty() ? "rural_settlement" : rank);
}
