#include "VanillaCountry.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <algorithm>
#include <ranges>
#include <sstream>

EU5::VanillaCountry::VanillaCountry(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::VanillaCountry::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& key, std::istream& theStream) {
		if (locationListKeys.contains(key))
		{
			// These we rewrite, so we only need the names.
			locationLists.emplace_back(key, commonItems::getStrings(theStream));
			return;
		}

		const auto& raw = commonItems::stringOfItem(theStream).getString();
		if (key == "capital")
		{
			std::stringstream valueStream(raw);
			capital = commonItems::getString(valueStream);
		}
		else if (key == "government")
		{
			// The ruler is in here, and we need to know who's ruling over what we keep.
			std::stringstream governmentStream(raw);
			parser governmentParser;
			governmentParser.registerKeyword("ruler", [this](std::istream& rulerStream) {
				ruler = commonItems::getString(rulerStream);
			});
			governmentParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
			governmentParser.parseStream(governmentStream);
		}
		else if (key == "include")
		{
			std::stringstream valueStream(raw);
			if (const auto& templateName = commonItems::getString(valueStream); templateName.starts_with("expl_"))
				discovery.templates.emplace(templateName);
		}
		else if (key.starts_with("discovered_"))
		{
			std::stringstream listStream(raw);
			for (const auto& name: commonItems::getStrings(listStream))
				discovery.lists[key].emplace(name);
		}
		items.emplace_back(key, raw);
	});
}

std::set<std::string> EU5::VanillaCountry::getLocations() const
{
	std::set<std::string> toReturn;
	for (const auto& locations: locationLists | std::views::values)
		toReturn.insert(locations.begin(), locations.end());
	return toReturn;
}

void EU5::VanillaCountry::removeLocations(const std::set<std::string>& theLocations)
{
	for (auto& locations: locationLists | std::views::values)
		std::erase_if(locations, [&theLocations](const std::string& location) {
			return theLocations.contains(location);
		});

	if (!capital.empty() && theLocations.contains(capital))
	{
		// Paris went to CK3. Our new capital is wherever we still own the most of, which for a country outside CK3's map is anywhere.
		capital.clear();
		for (const auto& [key, locations]: locationLists)
			if (key.starts_with("own") && !locations.empty())
			{
				capital = locations.front();
				break;
			}
	}
}

bool EU5::VanillaCountry::hasOwnedLocations() const
{
	return std::ranges::any_of(locationLists, [](const auto& list) {
		return (list.first.starts_with("own") || list.first == "add_pops_from_locations") && !list.second.empty();
	});
}
