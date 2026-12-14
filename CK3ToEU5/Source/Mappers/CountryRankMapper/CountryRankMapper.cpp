#include "CountryRankMapper.h"
#include "CommonRegexes.h"
#include "CountryRankMapping.h"
#include "Log.h"
#include "ParserHelpers.h"

void mappers::CountryRankMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing country rank mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << tierToRankMap.size() << " rules loaded.";
}

void mappers::CountryRankMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::CountryRankMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const CountryRankMapping theMapping(theStream);
		if (theMapping.getEU5Rank().empty())
			return;
		for (const auto& tier: theMapping.getCK3Tiers())
			tierToRankMap.emplace(tier, theMapping.getEU5Rank()); // First one wins.
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::CountryRankMapper::getEU5CountryRank(const std::string& ck3Tier) const
{
	if (const auto& rankItr = tierToRankMap.find(ck3Tier); rankItr != tierToRankMap.end())
		return rankItr->second;
	return std::nullopt;
}

std::optional<std::string> mappers::CountryRankMapper::getTierForTitle(const std::string& ck3Title)
{
	if (ck3Title.size() < 3 || ck3Title[1] != '_')
		return std::nullopt;
	switch (ck3Title[0])
	{
		case 'h':
			return "hegemony";
		case 'e':
			return "empire";
		case 'k':
			return "kingdom";
		case 'd':
			return "duchy";
		case 'c':
			return "county";
		case 'b':
			return "barony";
		default:
			return std::nullopt;
	}
}
