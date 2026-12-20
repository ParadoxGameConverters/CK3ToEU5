#include "DynastyMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::DynastyMapping::DynastyMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::DynastyMapping::registerKeys()
{
	registerKeyword("eu5", [this](std::istream& theStream) {
		eu5Dynasty = commonItems::getString(theStream);
	});
	registerKeyword("ck3", [this](std::istream& theStream) {
		ck3Keys.insert(commonItems::getString(theStream));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
