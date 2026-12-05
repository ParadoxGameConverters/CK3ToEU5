#include "ReligionMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::ReligionMapping::ReligionMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::ReligionMapping::registerKeys()
{
	registerKeyword("eu5", [this](std::istream& theStream) {
		eu5Religion = commonItems::getString(theStream);
	});
	registerKeyword("ck3", [this](std::istream& theStream) {
		ck3Faiths.insert(commonItems::getString(theStream));
	});
	registerKeyword("religious_head", [this](std::istream& theStream) {
		religiousHead = commonItems::getString(theStream);
	});
	registerKeyword("school", [this](std::istream& theStream) {
		eu5School = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
