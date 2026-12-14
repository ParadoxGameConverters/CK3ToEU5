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
		const HouseName houseName(theStream);
		if (houseName.foundScalar())
			return;
		houseNames[houseKey] = houseName;
	});
}

std::optional<std::string> CK3::HouseNameLoader::getNameForKey(const std::string& houseKey) const
{
	if (const auto& houseItr = houseNames.find(houseKey); houseItr != houseNames.end() && !houseItr->second.getName().empty())
		return houseItr->second.getName();
	return std::nullopt;
}

std::optional<std::string> CK3::HouseNameLoader::getPrefixForKey(const std::string& houseKey) const
{
	if (const auto& houseItr = houseNames.find(houseKey); houseItr != houseNames.end() && !houseItr->second.getPrefix().empty())
		return houseItr->second.getPrefix();
	return std::nullopt;
}
