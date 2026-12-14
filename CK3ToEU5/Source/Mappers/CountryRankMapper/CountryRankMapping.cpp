#include "CountryRankMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::CountryRankMapping::CountryRankMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::CountryRankMapping::registerKeys()
{
	registerKeyword("eu5", [this](std::istream& theStream) {
		eu5Rank = commonItems::getString(theStream);
	});
	registerKeyword("ck3", [this](std::istream& theStream) {
		ck3Tiers.emplace_back(commonItems::getString(theStream));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
