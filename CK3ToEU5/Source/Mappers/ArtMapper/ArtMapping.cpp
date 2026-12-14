#include "ArtMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::ArtMapping::ArtMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::ArtMapping::registerKeys()
{
	registerKeyword("eu5", [this](std::istream& theStream) {
		eu5Type = commonItems::getString(theStream);
	});
	registerKeyword("ck3", [this](std::istream& theStream) {
		ck3Types.insert(commonItems::getString(theStream));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
