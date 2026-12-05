#include "CultureMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void mappers::CultureMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing culture mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << cultureMapRules.size() << " rules loaded.";
}

void mappers::CultureMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::CultureMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const CultureMappingRule rule(theStream);
		if (rule.getEU5Culture().empty() || rule.getCK3Cultures().empty())
			return; // commented-out or half-written rules have nothing to say.
		cultureMapRules.emplace_back(rule);
		ck3Cultures.insert(rule.getCK3Cultures().begin(), rule.getCK3Cultures().end());
		eu5Cultures.insert(rule.getEU5Culture());
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::CultureMapper::cultureMatch(const std::string& ck3Culture,
	 const std::string& eu5Religion,
	 const std::set<std::string>& eu5Geography,
	 const std::string& eu5OwnerTag) const
{
	for (const auto& rule: cultureMapRules)
		if (const auto& match = rule.cultureMatch(ck3Culture, eu5Religion, eu5Geography, eu5OwnerTag); match)
			return match;
	return std::nullopt;
}

std::optional<std::string> mappers::CultureMapper::cultureRegionalMatch(const std::string& ck3Culture,
	 const std::string& eu5Religion,
	 const std::set<std::string>& eu5Geography,
	 const std::string& eu5OwnerTag) const
{
	for (const auto& rule: cultureMapRules)
		if (const auto& match = rule.cultureRegionalMatch(ck3Culture, eu5Religion, eu5Geography, eu5OwnerTag); match)
			return match;
	return std::nullopt;
}

std::optional<std::string> mappers::CultureMapper::cultureNonRegionalNonReligiousMatch(const std::string& ck3Culture,
	 const std::string& eu5Religion,
	 const std::set<std::string>& eu5Geography,
	 const std::string& eu5OwnerTag) const
{
	for (const auto& rule: cultureMapRules)
		if (const auto& match = rule.cultureNonRegionalNonReligiousMatch(ck3Culture, eu5Religion, eu5Geography, eu5OwnerTag); match)
			return match;
	return std::nullopt;
}
