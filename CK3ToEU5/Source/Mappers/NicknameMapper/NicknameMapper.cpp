#include "NicknameMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "NicknameMapping.h"
#include "ParserHelpers.h"

void mappers::NicknameMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing nickname mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << ck3ToEU5NicknameMap.size() << " rules loaded.";
}

void mappers::NicknameMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::NicknameMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const NicknameMapping theMapping(theStream);
		if (theMapping.getEU5Nickname().empty())
			return;
		for (const auto& ck3Nickname: theMapping.getCK3Nicknames())
			ck3ToEU5NicknameMap.emplace(ck3Nickname, theMapping.getEU5Nickname()); // First one wins.
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::NicknameMapper::getEU5Nickname(const std::string& ck3Nickname) const
{
	if (const auto& nicknameItr = ck3ToEU5NicknameMap.find(ck3Nickname); nicknameItr != ck3ToEU5NicknameMap.end())
		return nicknameItr->second;
	return std::nullopt;
}
