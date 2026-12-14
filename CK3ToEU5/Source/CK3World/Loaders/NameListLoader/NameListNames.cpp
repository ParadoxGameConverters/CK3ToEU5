#include "NameListNames.h"
#include "CommonFunctions.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <algorithm>

CK3::NameListNames::NameListNames(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::NameListNames::registerKeys()
{
	registerRegex(commonItems::integerRegex, [this](const std::string& unused, std::istream& theStream) {
		const NameListNames weightedNames(theStream);
		for (const auto& name: weightedNames.getNames())
			addName(name);
	});
	registerRegex(commonItems::stringRegex, [this](const std::string& name, std::istream& theStream) {
		addName(name);
	});
	registerRegex(commonItems::quotedStringRegex, [this](const std::string& name, std::istream& theStream) {
		addName(commonItems::remQuotes(name));
	});
}

void CK3::NameListNames::addName(const std::string& name)
{
	if (!name.empty() && std::ranges::find(names, name) == names.end())
		names.emplace_back(name);
}
