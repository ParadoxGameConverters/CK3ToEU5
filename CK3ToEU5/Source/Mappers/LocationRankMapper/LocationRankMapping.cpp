#include "LocationRankMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::LocationRankMapping::LocationRankMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::LocationRankMapping::registerKeys()
{
	registerKeyword("eu5", [this](std::istream& theStream) {
		eu5LocationRank = commonItems::getString(theStream);
	});
	registerKeyword("ck3", [this](std::istream& theStream) {
		ck3Holdings.insert(commonItems::getString(theStream));
	});
	registerKeyword("min_buildings", [this](std::istream& theStream) {
		minBuildings = commonItems::getInt(theStream);
	});
	registerKeyword("min_prosperity", [this](std::istream& theStream) {
		minProsperity = commonItems::getInt(theStream);
	});
	registerKeyword("capital", [this](std::istream& theStream) {
		capitalOnly = commonItems::getString(theStream) == "yes";
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

bool mappers::LocationRankMapping::match(const std::string& ck3Holding, const int buildingLevels, const bool isCapital, const int prosperity) const
{
	if (eu5LocationRank.empty())
		return false;
	if (capitalOnly && !isCapital)
		return false;
	if (!ck3Holdings.empty() && !ck3Holdings.contains(ck3Holding))
		return false;
	return buildingLevels >= minBuildings && prosperity >= minProsperity;
}
