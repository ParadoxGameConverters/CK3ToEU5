#include "DevWeightsMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <algorithm>

void mappers::DevWeightsMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing development weights.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> Development weights: holding " << devFromHolding << ", size " << devFromSize << ", building " << devFromBuilding
							  << ", prosperity " << devFromProsperity << ".";
}

void mappers::DevWeightsMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::DevWeightsMapper::registerKeys()
{
	registerKeyword("dev_from_holding", [this](std::istream& theStream) {
		devFromHolding = commonItems::getDouble(theStream);
	});
	registerKeyword("dev_from_size", [this](std::istream& theStream) {
		devFromSize = commonItems::getDouble(theStream);
	});
	registerKeyword("dev_from_building", [this](std::istream& theStream) {
		devFromBuilding = commonItems::getDouble(theStream);
	});
	registerKeyword("dev_from_prosperity", [this](std::istream& theStream) {
		devFromProsperity = commonItems::getDouble(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

double mappers::DevWeightsMapper::getBaronyDevelopment(const int provinceSizeLevel, const int buildingLevels) const
{
	// A size 0 or negative province is a broken save; treat it as size 1.
	return devFromHolding + std::max(provinceSizeLevel - 1, 0) * devFromSize + std::max(buildingLevels, 0) * devFromBuilding;
}
