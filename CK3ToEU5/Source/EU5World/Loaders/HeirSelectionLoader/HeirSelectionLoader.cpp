#include "HeirSelectionLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <algorithm>
#include <ranges>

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
	const auto specialSuccessions = std::ranges::count_if(heirSelections | std::views::values, &HeirSelection::hasSpecialSuccession);
	Log(LogLevel::Info) << "<> " << heirSelections.size() << " heir selections loaded, " << specialSuccessions << " of them elect from the clergy.";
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
		heirSelections.insert_or_assign(heirSelection, HeirSelection(theStream)); // A later file redefining it has the last word.
	});
}

std::optional<EU5::HeirSelection> EU5::HeirSelectionLoader::getHeirSelection(const std::string& heirSelection) const
{
	if (const auto& selectionItr = heirSelections.find(heirSelection); selectionItr != heirSelections.end())
		return selectionItr->second;
	return std::nullopt;
}

bool EU5::HeirSelectionLoader::hasSpecialSuccession(const std::string& heirSelection) const
{
	const auto& selectionItr = heirSelections.find(heirSelection);
	return selectionItr != heirSelections.end() && selectionItr->second.hasSpecialSuccession();
}
