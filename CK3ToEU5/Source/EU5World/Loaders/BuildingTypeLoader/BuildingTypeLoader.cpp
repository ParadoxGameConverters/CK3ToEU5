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
		std::map<std::string, std::string> said; // rank -> yes, no, setup_only
		parser buildingParser;
		for (const std::string rank: {"rural_settlement", "town", "city"})
			buildingParser.registerKeyword(rank, [&said, rank](std::istream& rankStream) {
				said[rank] = commonItems::getString(rankStream);
			});
		buildingParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
		buildingParser.parseStream(theStream);

		std::set<std::string> forbidden;
		for (const auto& [rank, answer]: said)
			if (answer == "no")
				forbidden.emplace(rank);
		if (said.size() == 1 && said.contains("rural_settlement") && said.at("rural_settlement") == "yes")
			forbidden.insert({"town", "city"});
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
