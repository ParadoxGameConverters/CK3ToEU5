#include "GovernmentMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void mappers::GovernmentMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing government mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << mappings.size() << " rules loaded.";
}

void mappers::GovernmentMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::GovernmentMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const GovernmentMapping theMapping(theStream);
		if (theMapping.getEU5GovernmentType().empty() || (theMapping.getCK3Governments().empty() && !theMapping.getCK3Title()))
			return;
		mappings.emplace_back(theMapping);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<mappers::GovernmentMapping> mappers::GovernmentMapper::matchGovernment(const std::string& ck3Government, const std::string& ck3Title) const
{
	// Title links first, wherever they are in the file.
	if (!ck3Title.empty())
		for (const auto& mapping: mappings)
			if (mapping.getCK3Title() && mapping.matchGovernment(ck3Government, ck3Title))
				return mapping;

	for (const auto& mapping: mappings)
		if (!mapping.getCK3Title() && mapping.matchGovernment(ck3Government))
			return mapping;

	return std::nullopt;
}

std::optional<std::string> mappers::GovernmentMapper::getEU5GovernmentType(const std::string& ck3Government, const std::string& ck3Title) const
{
	if (const auto& match = matchGovernment(ck3Government, ck3Title); match)
		return match->getEU5GovernmentType();
	return std::nullopt;
}
