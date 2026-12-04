#include "LanguageMapper.h"
#include "CommonRegexes.h"
#include "LanguageMapping.h"
#include "Log.h"
#include "ParserHelpers.h"

void mappers::LanguageMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing language mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << ck3ToEU5LanguageMap.size() << " rules loaded.";
}

void mappers::LanguageMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::LanguageMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const LanguageMapping theMapping(theStream);
		if (theMapping.getEU5Language().empty())
			return;
		for (const auto& ck3Language: theMapping.getCK3Languages())
			ck3ToEU5LanguageMap.emplace(ck3Language, theMapping.getEU5Language()); // First one wins.
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::LanguageMapper::getEU5Language(const std::string& ck3Language) const
{
	if (const auto& languageItr = ck3ToEU5LanguageMap.find(ck3Language); languageItr != ck3ToEU5LanguageMap.end())
		return languageItr->second;
	return std::nullopt;
}
