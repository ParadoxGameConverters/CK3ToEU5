#include "VanillaBlock.h"
#include "CommonFunctions.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <algorithm>

namespace
{
std::optional<std::string> simpleValue(const std::string& raw)
{
	// raw is "= value", "= "value"" or "= { ... }". Only the first two are simple.
	auto value = raw;
	if (value.starts_with("="))
		value = value.substr(1);
	const auto first = value.find_first_not_of(" \t");
	if (first == std::string::npos)
		return std::nullopt;
	value = value.substr(first);
	if (value.starts_with("{"))
		return std::nullopt;
	return commonItems::remQuotes(value);
}
} // namespace

EU5::VanillaBlock::VanillaBlock(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::VanillaBlock::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& key, std::istream& theStream) {
		items.emplace_back(key, commonItems::stringOfItem(theStream).getString());
	});
}

std::optional<std::string> EU5::VanillaBlock::getValue(const std::string& key) const
{
	for (const auto& [itemKey, raw]: items)
		if (itemKey == key)
			if (const auto& value = simpleValue(raw); value)
				return value;
	return std::nullopt;
}

std::vector<std::string> EU5::VanillaBlock::getValues(const std::string& key) const
{
	std::vector<std::string> toReturn;
	for (const auto& [itemKey, raw]: items)
		if (itemKey == key)
			if (const auto& value = simpleValue(raw); value)
				toReturn.emplace_back(*value);
	return toReturn;
}

bool EU5::VanillaBlock::hasItem(const std::string& key) const
{
	return std::ranges::any_of(items, [&key](const auto& item) {
		return item.first == key;
	});
}

void EU5::VanillaBlock::removeItemsWithValue(const std::string& key, const std::string& value)
{
	std::erase_if(items, [&key, &value](const auto& item) {
		return item.first == key && simpleValue(item.second) == value;
	});
}

std::string EU5::VanillaBlock::toString(const std::string& key) const
{
	std::string toReturn = key + " = {\n";
	for (const auto& [itemKey, raw]: items)
		toReturn += "\t" + itemKey + " " + raw + "\n";
	toReturn += "}";
	return toReturn;
}
