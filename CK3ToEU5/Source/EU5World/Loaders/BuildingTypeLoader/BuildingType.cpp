#include "BuildingType.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU5::BuildingType::BuildingType(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::BuildingType::registerKeys()
{
	registerRegex("rural_settlement|town|city", [this](const std::string& rank, std::istream& theStream) {
		rankAnswers[rank] = commonItems::getString(theStream);
	});
	registerKeyword("location_potential", [this](std::istream& theStream) {
		locationPotential = commonItems::stringOfItem(theStream).getString();
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::set<std::string> EU5::BuildingType::getForbiddenRanks() const
{
	std::set<std::string> forbiddenRanks;
	for (const auto& [rank, answer]: rankAnswers)
		if (answer == "no")
			forbiddenRanks.emplace(rank);
	if (rankAnswers.size() == 1 && rankAnswers.contains("rural_settlement") && rankAnswers.at("rural_settlement") == "yes")
		forbiddenRanks.insert({"town", "city"});
	return forbiddenRanks;
}
