#include "HouseName.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

CK3::HouseName::HouseName(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::HouseName::registerKeys()
{
	registerKeyword("name", [this](std::istream& theStream) {
		name = commonItems::getString(theStream);
	});
	registerKeyword("prefix", [this](std::istream& theStream) {
		prefix = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
