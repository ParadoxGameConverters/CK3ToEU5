#include "GovernmentMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <algorithm>

mappers::GovernmentMapping::GovernmentMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::GovernmentMapping::registerKeys()
{
	registerKeyword("eu5", [this](std::istream& theStream) {
		eu5GovernmentType = commonItems::getString(theStream);
	});
	registerKeyword("ck3", [this](std::istream& theStream) {
		ck3Governments.insert(commonItems::getString(theStream));
	});
	registerKeyword("ck3title", [this](std::istream& theStream) {
		ck3Title = commonItems::getString(theStream);
	});
	registerKeyword("reform", [this](std::istream& theStream) {
		const auto reform = commonItems::getString(theStream);
		if (std::ranges::find(reforms, reform) == reforms.end())
			reforms.emplace_back(reform);
	});
	registerKeyword("heir_selection", [this](std::istream& theStream) {
		heirSelection = commonItems::getString(theStream);
	});
	registerKeyword("laws", [this](std::istream& theStream) {
		for (const auto& [law, policy]: commonItems::assignments(theStream).getAssignments())
			laws[law] = policy;
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

bool mappers::GovernmentMapping::matchGovernment(const std::string& ck3Government, const std::string& incTitle) const
{
	// A title link wants that title, and if it also lists governments, one of those.
	if (ck3Title)
	{
		if (incTitle != *ck3Title)
			return false;
		return ck3Governments.empty() || ck3Governments.contains(ck3Government);
	}
	return ck3Governments.contains(ck3Government);
}
