#include "RegnalNameMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "RegnalNameMapping.h"

void mappers::RegnalNameMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing regnal name mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << ck3ToEU5RegnalNameMap.size() << " rules loaded.";
}

void mappers::RegnalNameMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::RegnalNameMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const RegnalNameMapping theMapping(theStream);
		if (theMapping.getEU5RegnalName().empty())
			return;
		for (const auto& ck3RegnalName: theMapping.getCK3RegnalNames())
			ck3ToEU5RegnalNameMap.emplace(ck3RegnalName, theMapping.getEU5RegnalName()); // First one wins.
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::RegnalNameMapper::getEU5RegnalName(const std::string& ck3RegnalName) const
{
	if (const auto& nameItr = ck3ToEU5RegnalNameMap.find(ck3RegnalName); nameItr != ck3ToEU5RegnalNameMap.end())
		return nameItr->second;
	return std::nullopt;
}
