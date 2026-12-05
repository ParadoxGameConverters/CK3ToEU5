#include "HeritageMapper.h"
#include "CommonRegexes.h"
#include "HeritageMapping.h"
#include "Log.h"
#include "ParserHelpers.h"

void mappers::HeritageMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing heritage mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << heritageToGroups.size() << " rules loaded.";
}

void mappers::HeritageMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::HeritageMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const HeritageMapping theMapping(theStream);
		if (theMapping.getHeritage().empty() || theMapping.getEU5CultureGroups().empty())
			return;
		if (heritageToGroups.contains(theMapping.getHeritage()))
		{
			Log(LogLevel::Warning) << "Heritage " << theMapping.getHeritage() << " is mapped twice in heritage rules, keeping the first one.";
			return;
		}
		heritageToGroups.emplace(theMapping.getHeritage(), theMapping.getEU5CultureGroups());
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::vector<std::string> mappers::HeritageMapper::getEU5CultureGroups(const std::string& ck3Heritage) const
{
	if (const auto& groupsItr = heritageToGroups.find(ck3Heritage); groupsItr != heritageToGroups.end())
		return groupsItr->second;
	return {};
}
