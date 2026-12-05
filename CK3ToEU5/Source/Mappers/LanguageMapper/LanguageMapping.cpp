#include "LanguageMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::LanguageMapping::LanguageMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::LanguageMapping::registerKeys()
{
	registerKeyword("eu5", [this](std::istream& theStream) {
		eu5Language = commonItems::getString(theStream);
	});
	registerKeyword("ck3", [this](std::istream& theStream) {
		ck3Languages.insert(commonItems::getString(theStream));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
