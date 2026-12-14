#include "Unit.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

CK3::Unit::Unit(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::Unit::registerKeys()
{
	registerKeyword("owner", [this](std::istream& theStream) {
		ownerID = commonItems::getLlong(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
