#include "TitleHistoryName.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

CK3::TitleHistoryName::TitleHistoryName(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::TitleHistoryName::registerKeys()
{
	registerKeyword("date", [this](std::istream& theStream) {
		theDate = date(commonItems::getString(theStream));
	});
	registerKeyword("name", [this](std::istream& theStream) {
		name = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
