#include "ReligionGroupMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "ReligionGroupMapping.h"

void mappers::ReligionGroupMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing religion group mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << ck3ToEU5GroupMap.size() << " rules loaded.";
}

void mappers::ReligionGroupMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::ReligionGroupMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const ReligionGroupMapping theMapping(theStream);
		if (theMapping.getEU5ReligionGroup().empty())
			return;
		for (const auto& ck3Religion: theMapping.getCK3Religions())
			ck3ToEU5GroupMap.emplace(ck3Religion, theMapping.getEU5ReligionGroup()); // First one wins.
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::ReligionGroupMapper::getEU5ReligionGroup(const std::string& ck3Religion, const std::string& ck3Family) const
{
	if (const auto& groupItr = ck3ToEU5GroupMap.find(ck3Religion); groupItr != ck3ToEU5GroupMap.end())
		return groupItr->second;
	if (!ck3Family.empty())
		if (const auto& familyItr = ck3ToEU5GroupMap.find(ck3Family); familyItr != ck3ToEU5GroupMap.end())
			return familyItr->second;
	return std::nullopt;
}
