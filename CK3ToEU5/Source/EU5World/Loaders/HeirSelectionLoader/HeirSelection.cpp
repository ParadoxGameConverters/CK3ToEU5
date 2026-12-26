#include "HeirSelection.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <algorithm>
#include <regex>

namespace
{
// Nobody we bring along is a praefecta (legally a man), or unsuited to rule. Those two change nothing for us.
const std::set<std::string> knownScores{"HEIR_SELECTION_MALE_DESC",
	 "HEIR_SELECTION_LEGALLY_MALE_DESC",
	 "HEIR_SELECTION_OLDER_HEIR_DESC",
	 "HEIR_SELECTION_YOUNGER_HEIR_DESC",
	 "HEIR_SELECTION_IS_UNSUITED_TO_RULE_DESC"};
} // namespace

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
	registerKeyword("traverse_family_tree", [this](std::istream& theStream) {
		traverseFamilyTree = commonItems::getString(theStream) == "yes";
	});
	registerKeyword("allow_children", [this](std::istream& theStream) {
		allowChildren = commonItems::getString(theStream) == "yes";
	});
	registerKeyword("allow_female", [this](std::istream& theStream) {
		allowFemale = commonItems::getString(theStream) == "yes";
	});
	registerKeyword("allow_male", [this](std::istream& theStream) {
		allowMale = commonItems::getString(theStream) == "yes";
	});
	registerKeyword("sibling_score", [this](std::istream& theStream) {
		const auto score = commonItems::stringOfItem(theStream).getString();
		const std::regex description("desc\\s*=\\s*\"?(\\w+)");
		for (std::sregex_iterator match(score.begin(), score.end(), description), end; match != end; ++match)
			siblingScores.emplace((*match)[1].str());
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

bool EU5::HeirSelection::isHereditary() const
{
	if (!traverseFamilyTree || !allowChildren)
		return false;
	if (siblingScores.contains("HEIR_SELECTION_OLDER_HEIR_DESC") == siblingScores.contains("HEIR_SELECTION_YOUNGER_HEIR_DESC"))
		return false; // Age decides nothing, or we can't tell how.
	return std::ranges::includes(knownScores, siblingScores);
}
