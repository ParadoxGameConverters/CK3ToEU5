#include "TraitMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <algorithm>
#include <ranges>

void mappers::TraitMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing trait mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	size_t count = 0;
	for (const auto& traits: categories | std::views::values)
		count += traits.size();
	Log(LogLevel::Info) << "<> " << count << " rules loaded.";
}

void mappers::TraitMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::TraitMapper::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& category, std::istream& theStream) {
		auto& categoryTraits = categories[category];

		commonItems::parser traitParser;
		traitParser.registerRegex(commonItems::catchallRegex, [&categoryTraits, &category](const std::string& eu5Trait, std::istream& traitStream) {
			auto& weights = categoryTraits[eu5Trait];
			for (const auto& [ck3Trait, weight]: commonItems::assignments(traitStream).getAssignments())
			{
				try
				{
					weights[ck3Trait] = std::stoi(weight);
				}
				catch (const std::exception&)
				{
					Log(LogLevel::Warning) << "Trait map " << category << "/" << eu5Trait << ": weight " << weight << " for " << ck3Trait << " isn't a number.";
				}
			}
		});
		traitParser.parseStream(theStream);
	});
}

std::vector<std::string> mappers::TraitMapper::getEU5Traits(const std::string& category, const std::set<std::string>& ck3Traits, const size_t maxTraits) const
{
	const auto& categoryItr = categories.find(category);
	if (categoryItr == categories.end())
		return {};

	std::vector<std::pair<std::string, int>> candidates;
	for (const auto& [eu5Trait, weights]: categoryItr->second)
	{
		int score = 0;
		bool vetoed = false;
		for (const auto& [ck3Trait, weight]: weights)
		{
			if (!ck3Traits.contains(ck3Trait))
				continue;
			if (weight <= VETO)
			{
				vetoed = true;
				break;
			}
			score += weight;
		}
		if (!vetoed && score > 0)
			candidates.emplace_back(eu5Trait, score);
	}

	// Highest score first. The map gave us alphabetical order already, and stable_sort keeps it for ties.
	std::ranges::stable_sort(candidates, [](const auto& lhs, const auto& rhs) {
		return lhs.second > rhs.second;
	});

	std::vector<std::string> toReturn;
	for (const auto& eu5Trait: candidates | std::views::keys)
	{
		if (maxTraits && toReturn.size() >= maxTraits)
			break;
		toReturn.emplace_back(eu5Trait);
	}
	return toReturn;
}
