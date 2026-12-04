#include "BuildingTypeLoader.h"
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
	registerRegex(commonItems::catchallRegex, [this](const std::string& building, std::istream& theStream) {
		if (building.starts_with("@"))
		{
			commonItems::ignoreItem(building, theStream); // a script variable, not a building
			return;
		}
		std::set<std::string> forbidden;
		parser buildingParser;
		for (const std::string rank: {"rural_settlement", "town", "city"})
			buildingParser.registerKeyword(rank, [&forbidden, rank](std::istream& rankStream) {
				if (commonItems::getString(rankStream) == "no")
					forbidden.emplace(rank);
			});
		buildingParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
		buildingParser.parseStream(theStream);
		forbiddenRanks[building] = forbidden; // A later file redefining a building replaces it, as in the game.
	});
}

bool EU5::BuildingTypeLoader::isAllowed(const std::string& building, const std::string& rank) const
{
	const auto& buildingItr = forbiddenRanks.find(building);
	if (buildingItr == forbiddenRanks.end())
		return false;
	return !buildingItr->second.contains(rank.empty() ? "rural_settlement" : rank);
}
