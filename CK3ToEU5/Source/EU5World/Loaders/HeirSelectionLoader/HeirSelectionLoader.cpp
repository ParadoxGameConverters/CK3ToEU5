#include "HeirSelectionLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void EU5::HeirSelectionLoader::loadHeirSelections(const commonItems::ModFilesystem& modFS)
{
	registerKeys();
	for (const auto& file: modFS.GetAllFilesInFolder("in_game/common/heir_selections"))
	{
		if (file.extension() != ".txt")
			continue;
		parseFile(file);
	}
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << heirSelections.size() << " heir selections loaded, " << specialSuccessions.size() << " of them elect from the clergy.";
}

void EU5::HeirSelectionLoader::loadHeirSelections(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::HeirSelectionLoader::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& heirSelection, std::istream& theStream) {
		auto special = false;
		parser heirSelectionParser;
		heirSelectionParser.registerKeyword("custom_tags", [&special](std::istream& tagStream) {
			for (const auto& tag: commonItems::getStrings(tagStream))
				if (tag == "empty_heir_religion_law")
					special = true;
		});
		heirSelectionParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
		heirSelectionParser.parseStream(theStream);
		heirSelections.emplace(heirSelection);
		if (special)
			specialSuccessions.emplace(heirSelection);
		else
			specialSuccessions.erase(heirSelection); // A later file redefining it has the last word.
	});
}
