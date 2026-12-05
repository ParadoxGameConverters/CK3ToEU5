#include "LocationRankMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void mappers::LocationRankMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing location rank mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << mappings.size() << " rules loaded.";
}

void mappers::LocationRankMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::LocationRankMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const LocationRankMapping theMapping(theStream);
		if (theMapping.getEU5LocationRank().empty())
			return;
		mappings.emplace_back(theMapping);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::LocationRankMapper::getEU5LocationRank(const std::string& ck3Holding,
	 const int buildingLevels,
	 const bool isCapital,
	 const int prosperity) const
{
	for (const auto& mapping: mappings)
		if (mapping.match(ck3Holding, buildingLevels, isCapital, prosperity))
			return mapping.getEU5LocationRank();
	return std::nullopt;
}
