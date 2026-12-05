#include "ReligionMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "ReligionMapping.h"

void mappers::ReligionMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing religion mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << ck3FaithToEU5Map.size() << " faiths and " << religiousHeadToEU5Map.size() << " religious heads loaded.";
}

void mappers::ReligionMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::ReligionMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const ReligionMapping theMapping(theStream);
		if (theMapping.getEU5Religion().empty())
			return;
		const EU5ReligionTarget target{theMapping.getEU5Religion(), theMapping.getEU5School()};

		// First one wins, for heads and faiths alike.
		if (theMapping.getReligiousHead())
			religiousHeadToEU5Map.emplace(*theMapping.getReligiousHead(), target);
		for (const auto& ck3Faith: theMapping.getCK3Faiths())
			ck3FaithToEU5Map.emplace(ck3Faith, target);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<mappers::ReligionMapper::EU5ReligionTarget> mappers::ReligionMapper::findTarget(const std::string& ck3Faith,
	 const std::string& ck3ReligiousHead) const
{
	if (!ck3ReligiousHead.empty())
		if (const auto& headItr = religiousHeadToEU5Map.find(ck3ReligiousHead); headItr != religiousHeadToEU5Map.end())
			return headItr->second;
	if (const auto& faithItr = ck3FaithToEU5Map.find(ck3Faith); faithItr != ck3FaithToEU5Map.end())
		return faithItr->second;
	return std::nullopt;
}

std::optional<std::string> mappers::ReligionMapper::getEU5Religion(const std::string& ck3Faith, const std::string& ck3ReligiousHead) const
{
	if (const auto& target = findTarget(ck3Faith, ck3ReligiousHead); target)
		return target->religion;
	return std::nullopt;
}

std::optional<std::string> mappers::ReligionMapper::getEU5School(const std::string& ck3Faith, const std::string& ck3ReligiousHead) const
{
	if (const auto& target = findTarget(ck3Faith, ck3ReligiousHead); target)
		return target->school;
	return std::nullopt;
}
