#include "GovernmentType.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU5::GovernmentType::GovernmentType(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::GovernmentType::registerKeys()
{
	registerKeyword("heir_selection", [this](std::istream& theStream) {
		heirSelections.emplace(commonItems::getString(theStream));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
