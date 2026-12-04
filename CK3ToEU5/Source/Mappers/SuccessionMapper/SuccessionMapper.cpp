#include "SuccessionMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void mappers::SuccessionMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing succession mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << mappings.size() << " rules loaded.";
}

void mappers::SuccessionMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::SuccessionMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const SuccessionMapping theMapping(theStream);
		if (theMapping.getEU5HeirSelection().empty() || theMapping.getCK3SuccessionLaws().empty())
			return;
		mappings.emplace_back(theMapping);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::SuccessionMapper::getHeirSelection(const std::string& ck3SuccessionLaw, const std::string& ck3GenderLaw) const
{
	for (const auto& mapping: mappings)
		if (const auto& match = mapping.match(ck3SuccessionLaw, ck3GenderLaw); match)
			return match;
	return std::nullopt;
}
