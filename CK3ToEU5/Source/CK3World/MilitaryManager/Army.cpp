#include "Army.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

CK3::Army::Army(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::Army::registerKeys()
{
	registerKeyword("unit", [this](std::istream& theStream) {
		unitID = commonItems::getLlong(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
