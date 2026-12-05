#include "BuildingMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::BuildingMapping::BuildingMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::BuildingMapping::registerKeys()
{
	registerKeyword("eu5", [this](std::istream& theStream) {
		eu5Building = commonItems::getString(theStream);
	});
	registerKeyword("ck3", [this](std::istream& theStream) {
		ck3Patterns.emplace_back(commonItems::getString(theStream));
	});
	registerKeyword("min_level", [this](std::istream& theStream) {
		minLevel = commonItems::getInt(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

bool mappers::BuildingMapping::match(const std::string& ck3Family, const int level) const
{
	if (eu5Building.empty() || level < minLevel)
		return false;
	for (const auto& pattern: ck3Patterns)
		if (wildcardMatch(pattern, ck3Family))
			return true;
	return false;
}

bool mappers::BuildingMapping::wildcardMatch(const std::string& pattern, const std::string& name)
{
	// Plain greedy glob with backtracking to the last *. Patterns are short, so no need for anything clever.
	size_t p = 0;
	size_t n = 0;
	std::optional<size_t> starPos;
	size_t starMatch = 0;

	while (n < name.size())
	{
		if (p < pattern.size() && pattern[p] != '*' && pattern[p] == name[n])
		{
			++p;
			++n;
		}
		else if (p < pattern.size() && pattern[p] == '*')
		{
			starPos = p++;
			starMatch = n;
		}
		else if (starPos)
		{
			p = *starPos + 1;
			n = ++starMatch;
		}
		else
			return false;
	}
	while (p < pattern.size() && pattern[p] == '*')
		++p;
	return p == pattern.size();
}
