#include "HouseNameLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void CK3::HouseNameLoader::loadHouseNames(const commonItems::ModFilesystem& modFS)
{
	registerKeys();
	for (const auto& file: modFS.GetAllFilesInFolder("common/dynasty_houses"))
	{
		if (file.extension() != ".txt")
			continue;
		parseFile(file);
	}
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << houseNames.size() << " house names loaded.";
}

void CK3::HouseNameLoader::loadHouseNames(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::HouseNameLoader::registerKeys()
{
	registerRegex("@.*", commonItems::ignoreItem);
	registerRegex(commonItems::catchallRegex, [this](const std::string& houseKey, std::istream& theStream) {
		HouseName houseName;
		parser houseParser;
		houseParser.registerKeyword("name", [&houseName](std::istream& nameStream) {
			houseName.name = commonItems::getString(nameStream);
		});
		houseParser.registerKeyword("prefix", [&houseName](std::istream& prefixStream) {
			houseName.prefix = commonItems::getString(prefixStream);
		});
		houseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
		houseParser.parseStream(theStream);
		if (houseParser.foundScalar())
			return;
		houseNames[houseKey] = houseName;
	});
}

std::optional<std::string> CK3::HouseNameLoader::getNameForKey(const std::string& houseKey) const
{
	if (const auto& houseItr = houseNames.find(houseKey); houseItr != houseNames.end() && !houseItr->second.name.empty())
		return houseItr->second.name;
	return std::nullopt;
}

std::optional<std::string> CK3::HouseNameLoader::getPrefixForKey(const std::string& houseKey) const
{
	if (const auto& houseItr = houseNames.find(houseKey); houseItr != houseNames.end() && !houseItr->second.prefix.empty())
		return houseItr->second.prefix;
	return std::nullopt;
}
