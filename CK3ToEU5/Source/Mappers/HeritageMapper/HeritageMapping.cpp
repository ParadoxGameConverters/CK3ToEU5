#include "HeritageMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <algorithm>

mappers::HeritageMapping::HeritageMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::HeritageMapping::registerKeys()
{
	registerKeyword("heritage", [this](std::istream& theStream) {
		heritage = commonItems::getString(theStream);
	});
	registerKeyword("eu5", [this](std::istream& theStream) {
		const auto group = commonItems::getString(theStream);
		if (std::ranges::find(eu5CultureGroups, group) == eu5CultureGroups.end())
			eu5CultureGroups.emplace_back(group);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
