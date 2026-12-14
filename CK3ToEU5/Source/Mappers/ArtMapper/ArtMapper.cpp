#include "ArtMapper.h"
#include "ArtMapping.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void mappers::ArtMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing art mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << types.size() << " artifact types and " << rarities.size() << " rarities loaded.";
}

void mappers::ArtMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::ArtMapper::registerKeys()
{
	registerKeyword("rarity", [this](std::istream& theStream) {
		rarities.insert(commonItems::getString(theStream));
	});
	registerKeyword("link", [this](std::istream& theStream) {
		const ArtMapping theMapping(theStream);
		if (theMapping.getEU5Type().empty())
		{
			Log(LogLevel::Warning) << "An art link names no eu5 work of art type. Skipping it.";
			return;
		}
		for (const auto& ck3Type: theMapping.getCK3Types())
			if (!types.emplace(ck3Type, theMapping.getEU5Type()).second)
				Log(LogLevel::Warning) << "CK3 artifact type " << ck3Type << " is mapped twice in art_map.txt, keeping the first one.";
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::ArtMapper::getEU5Type(const std::string& ck3Type) const
{
	if (const auto& typeItr = types.find(ck3Type); typeItr != types.end())
		return typeItr->second;
	return std::nullopt;
}
