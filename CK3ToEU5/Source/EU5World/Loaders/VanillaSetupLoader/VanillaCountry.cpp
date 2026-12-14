#include "VanillaCountry.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include "VanillaBlock.h"
#include <algorithm>
#include <ranges>
#include <sstream>

EU5::VanillaCountry::VanillaCountry(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	governmentParser.clearRegisteredKeywords();
}

void EU5::VanillaCountry::registerKeys()
{
	// The ownership lists we rewrite, so we only need the names. Everything else we keep as it is, and peek into a few.
	for (const auto& listKey: locationListKeys)
		registerKeyword(listKey, [this](const std::string& key, std::istream& theStream) {
			locationLists.emplace_back(key, commonItems::getStrings(theStream));
		});
	registerKeyword("capital", [this](const std::string& key, std::istream& theStream) {
		std::stringstream valueStream(keepItem(key, theStream));
		capital = commonItems::getString(valueStream);
	});
	registerKeyword("government", [this](const std::string& key, std::istream& theStream) {
		// The ruler is in here, and we need to know who's ruling over what we keep.
		std::stringstream governmentStream(keepItem(key, theStream));
		governmentParser.parseStream(governmentStream);
	});
	registerKeyword("include", [this](const std::string& key, std::istream& theStream) {
		std::stringstream valueStream(keepItem(key, theStream));
		if (const auto& templateName = commonItems::getString(valueStream); templateName.starts_with("expl_"))
			discovery.templates.emplace(templateName);
	});
	registerRegex("discovered_.*", [this](const std::string& key, std::istream& theStream) {
		std::stringstream listStream(keepItem(key, theStream));
		for (const auto& name: commonItems::getStrings(listStream))
			discovery.lists[key].emplace(name);
	});
	registerRegex(commonItems::catchallRegex, [this](const std::string& key, std::istream& theStream) {
		keepItem(key, theStream);
	});

	governmentParser.registerKeyword("ruler", [this](std::istream& theStream) {
		ruler = commonItems::getString(theStream);
	});
	governmentParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

const std::string& EU5::VanillaCountry::keepItem(const std::string& key, std::istream& theStream)
{
	items.emplace_back(key, commonItems::stringOfItem(theStream).getString());
	return items.back().second;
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
		// The capital went to a CK3 country. The new one is the first location the country still owns.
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

std::set<std::string> EU5::VanillaCountry::getOwnedLocations() const
{
	std::set<std::string> toReturn;
	for (const auto& [key, locations]: locationLists)
		if (key.starts_with("own"))
			toReturn.insert(locations.begin(), locations.end());
	return toReturn;
}

void EU5::VanillaCountry::makeAbsent()
{
	// Vanilla sets up its own countries that aren't on the map (FIN, the releasables) with their templates and
	// government = { ruler = random }. A country that lost all its land gets the same: it keeps its templates and the kind of
	// government it has, and loses everything that names its land or its people.
	static const std::set<std::string> droppedKeys{"capital", "dynasty", "variables", "timed_modifier", "revolt", "rebellion_demand"};
	static const std::set<std::string> droppedGovernmentKeys{"ruler",
		 "ruler_term",
		 "heir",
		 "consort",
		 "regency",
		 "active_regent",
		 "start_regency_date",
		 "end_regency_date",
		 "designated_heir_reason",
		 "regnal_numbers"};

	locationLists.clear();
	capital.clear();
	ruler.clear();
	std::erase_if(items, [](const auto& item) {
		return droppedKeys.contains(item.first);
	});
	auto hasGovernment = false;
	for (auto& [key, raw]: items)
	{
		if (key != "government")
			continue;
		std::stringstream governmentStream(raw);
		VanillaBlock government(governmentStream);
		government.removeItemsIf([](const std::string& governmentKey, const VanillaBlock&) {
			return droppedGovernmentKeys.contains(governmentKey);
		});
		if (!hasGovernment)
			government.setValue("ruler", "random");
		raw = government.toString("").substr(1); // toString gives " = { ... }" for an empty key; items are kept as "= { ... }".
		hasGovernment = true;
	}
	if (!hasGovernment)
		items.emplace_back("government", "= {\n\truler = random\n}");
}
