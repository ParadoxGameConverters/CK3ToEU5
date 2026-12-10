#include "CK3Dynasty.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

namespace
{
constexpr long long noneID = 4294967295;
}

CK3::Dynasty::Dynasty(std::istream& theStream, const long long theID): ID(theID)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::Dynasty::registerKeys()
{
	registerKeyword("key", [this](std::istream& theStream) {
		key = commonItems::getString(theStream);
	});
	registerKeyword("coat_of_arms_id", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			coatID = theID;
	});
	registerKeyword("dynasty_head", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			headID = theID;
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
