#include "ReligionGroupMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::ReligionGroupMapping::ReligionGroupMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::ReligionGroupMapping::registerKeys()
{
	registerKeyword("eu5", [this](std::istream& theStream) {
		eu5ReligionGroup = commonItems::getString(theStream);
	});
	registerKeyword("ck3", [this](std::istream& theStream) {
		ck3Religions.insert(commonItems::getString(theStream));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
