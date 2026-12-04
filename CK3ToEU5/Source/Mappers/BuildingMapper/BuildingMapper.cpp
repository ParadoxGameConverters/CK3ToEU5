#include "BuildingMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <algorithm>

void mappers::BuildingMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing building mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << mappings.size() << " rules loaded.";
}

void mappers::BuildingMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::BuildingMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const BuildingMapping theMapping(theStream);
		if (theMapping.getEU5Building().empty() || theMapping.getCK3Patterns().empty())
			return;
		mappings.emplace_back(theMapping);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::pair<std::string, int> mappers::BuildingMapper::splitLevel(const std::string& ck3Building)
{
	const auto underscore = ck3Building.find_last_of('_');
	if (underscore == std::string::npos || underscore == 0 || underscore + 1 == ck3Building.size())
		return {ck3Building, 1};

	const auto suffix = ck3Building.substr(underscore + 1);
	if (suffix.size() > 3 || !std::ranges::all_of(suffix, [](const char c) {
			 return c >= '0' && c <= '9';
		 }))
		return {ck3Building, 1};

	return {ck3Building.substr(0, underscore), std::stoi(suffix)};
}

std::optional<std::string> mappers::BuildingMapper::getEU5Building(const std::string& ck3Building) const
{
	if (ck3Building.empty())
		return std::nullopt;

	const auto& [family, level] = splitLevel(ck3Building);
	for (const auto& mapping: mappings)
		if (mapping.match(family, level) || (family != ck3Building && mapping.match(ck3Building, level)))
		{
			if (mapping.getEU5Building() == "none")
				return std::nullopt;
			return mapping.getEU5Building();
		}

	return std::nullopt;
}
