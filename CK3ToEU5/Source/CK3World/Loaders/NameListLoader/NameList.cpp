#include "NameList.h"
#include "CommonRegexes.h"
#include "NameListNames.h"
#include "ParserHelpers.h"

CK3::NameList::NameList(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::NameList::registerKeys()
{
	registerKeyword("male_names", [this](std::istream& theStream) {
		maleNames = NameListNames(theStream).getNames();
	});
	registerKeyword("female_names", [this](std::istream& theStream) {
		femaleNames = NameListNames(theStream).getNames();
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
