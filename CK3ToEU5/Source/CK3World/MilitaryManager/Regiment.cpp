#include "Regiment.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

CK3::Regiment::Regiment(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	cachedParser.clearRegisteredKeywords();
}

void CK3::Regiment::registerKeys()
{
	registerKeyword("army", [this](std::istream& theStream) {
		armyID = commonItems::getLlong(theStream);
	});
	registerKeyword("cached", [this](std::istream& theStream) {
		cachedParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	cachedParser.registerKeyword("current", [this](std::istream& theStream) {
		men = commonItems::getInt(theStream);
	});
	cachedParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
