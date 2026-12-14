#include "DynamicTemplate.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

CK3::DynamicTemplate::DynamicTemplate(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::DynamicTemplate::registerKeys()
{
	registerKeyword("key", [this](std::istream& theStream) {
		dynamicKey = commonItems::getString(theStream);
	});
	registerKeyword("tier", [this](std::istream& theStream) {
		dynamicRank = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
