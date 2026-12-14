#include "TitleHistoryEntry.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

namespace
{
constexpr long long noneID = 4294967295;
}

CK3::TitleHistoryEntry::TitleHistoryEntry(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::TitleHistoryEntry::registerKeys()
{
	registerKeyword("holder", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			holderID = theID;
	});
	registerKeyword("type", [this](std::istream& theStream) {
		destroyed = commonItems::getString(theStream) == "destroyed";
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
