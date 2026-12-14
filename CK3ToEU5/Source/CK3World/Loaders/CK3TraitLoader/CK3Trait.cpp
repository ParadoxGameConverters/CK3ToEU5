#include "CK3Trait.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

CK3::Trait::Trait(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::Trait::registerKeys()
{
	registerKeyword("index", [this](std::istream& theStream) {
		index = commonItems::getInt(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
