#include "CoatKeys.h"
#include "CommonFunctions.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <sstream>

EU5::CoatKeys::CoatKeys(std::istream& theStream)
{
	// Scripted variables (@half = @[1/2]) are no coats, and the parser can't read their maths. Each stands on a line of its own, so we
	// drop those lines before parsing.
	std::stringstream script;
	for (std::string line; std::getline(theStream, line);)
		if (const auto start = line.find_first_not_of(" \t"); start == std::string::npos || line[start] != '@')
			script << line << "\n";
	commonItems::absorbBOM(script);

	registerKeys();
	parseStream(script);
	clearRegisteredKeywords();
}

void EU5::CoatKeys::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& key, std::istream& theStream) {
		// REPLACE_OR_CREATE:SWE and friends define SWE all the same.
		const auto colon = key.find(':');
		keys.emplace(colon == std::string::npos ? key : key.substr(colon + 1));
		commonItems::ignoreItem(key, theStream);
	});
}
