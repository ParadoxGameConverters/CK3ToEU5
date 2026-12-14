#include "LanguageNames.h"
#include "CommonFunctions.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU5::LanguageNames::LanguageNames(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::LanguageNames::registerKeys()
{
	// Name lists can carry a weight = { value = 8 } block and a trigger = { ... } amid the names, and the same list can appear several
	// times with different weights and triggers. We don't care for either, and they certainly aren't names.
	registerKeyword("weight", commonItems::ignoreItem);
	registerKeyword("trigger", commonItems::ignoreItem);
	registerRegex(commonItems::stringRegex, [this](const std::string& name, std::istream& theStream) {
		names.emplace_back(name);
	});
	registerRegex(commonItems::quotedStringRegex, [this](const std::string& name, std::istream& theStream) {
		names.emplace_back(commonItems::remQuotes(name));
	});
}
