#include "RelationMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::RelationMapping::RelationMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::RelationMapping::registerKeys()
{
	registerKeyword("eu5", [this](std::istream& theStream) {
		eu5Relation = commonItems::getString(theStream);
	});
	registerKeyword("ck3", [this](std::istream& theStream) {
		ck3Relations.insert(commonItems::getString(theStream));
	});
	registerKeyword("one_way", [this](std::istream& theStream) {
		oneWay = commonItems::getString(theStream) == "yes";
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
