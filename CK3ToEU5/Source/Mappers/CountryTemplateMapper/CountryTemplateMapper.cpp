#include "CountryTemplateMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void mappers::CountryTemplateMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing country template mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << mappings.size() << " rules loaded.";
}

void mappers::CountryTemplateMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::CountryTemplateMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const CountryTemplateMapping theMapping(theStream);
		if (theMapping.getTemplate().empty())
		{
			Log(LogLevel::Warning) << "A country template link names no template. Skipping it.";
			return;
		}
		mappings.emplace_back(theMapping);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::CountryTemplateMapper::getTemplate(const CountryProfile& profile) const
{
	for (const auto& mapping: mappings)
		if (mapping.matches(profile))
			return mapping.getTemplate();
	return std::nullopt;
}
