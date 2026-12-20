#include "DynastyMapper.h"
#include "CommonRegexes.h"
#include "DynastyMapping.h"
#include "Log.h"
#include "ParserHelpers.h"

void mappers::DynastyMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing dynasty mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << ck3ToEU5DynastyMap.size() << " rules loaded.";
}

void mappers::DynastyMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::DynastyMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const DynastyMapping theMapping(theStream);
		if (theMapping.getEU5Dynasty().empty())
			return;
		for (const auto& ck3Key: theMapping.getCK3Keys())
			ck3ToEU5DynastyMap.emplace(ck3Key, theMapping.getEU5Dynasty()); // First one wins.
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void mappers::DynastyMapper::dropUnknownDynasties(const std::set<std::string>& eu5Dynasties)
{
	std::set<std::string> unknown;
	std::erase_if(ck3ToEU5DynastyMap, [&eu5Dynasties, &unknown](const auto& link) {
		if (eu5Dynasties.contains(link.second))
			return false;
		unknown.insert(link.second);
		return true;
	});
	for (const auto& dynasty: unknown)
		Log(LogLevel::Warning) << "Dynasty map links to " << dynasty << ", which EU5 doesn't have. Those houses come along as they are.";
}

std::optional<std::string> mappers::DynastyMapper::getEU5Dynasty(const std::string& houseKey, const std::string& dynastyName) const
{
	for (const auto& key: {houseKey, dynastyName})
		if (const auto& dynastyItr = ck3ToEU5DynastyMap.find(key); !key.empty() && dynastyItr != ck3ToEU5DynastyMap.end())
			return dynastyItr->second;
	return std::nullopt;
}
