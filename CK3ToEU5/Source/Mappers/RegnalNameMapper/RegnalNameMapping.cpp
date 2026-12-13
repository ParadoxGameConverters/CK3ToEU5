#include "RegnalNameMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::RegnalNameMapping::RegnalNameMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::RegnalNameMapping::registerKeys()
{
	registerKeyword("eu5", [this](std::istream& theStream) {
		eu5RegnalName = commonItems::getString(theStream);
	});
	registerKeyword("ck3", [this](std::istream& theStream) {
		ck3RegnalNames.insert(commonItems::getString(theStream));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
