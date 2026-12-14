#include "HeirSelection.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU5::HeirSelection::HeirSelection(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::HeirSelection::registerKeys()
{
	registerKeyword("custom_tags", [this](std::istream& theStream) {
		for (const auto& tag: commonItems::getStrings(theStream))
			if (tag == "empty_heir_religion_law")
				specialSuccession = true;
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
