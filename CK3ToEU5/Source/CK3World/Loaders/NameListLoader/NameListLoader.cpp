#include "NameListLoader.h"
#include "CK3LocalizationLoader/CK3LocalizationLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <ranges>
#include <set>

void CK3::NameListLoader::loadNameLists(const commonItems::ModFilesystem& modFS)
{
	registerKeys();
	for (const auto& file: modFS.GetAllFilesInFolder("common/culture/name_lists"))
	{
		if (file.extension() != ".txt")
			continue;
		parseFile(file);
	}
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << nameLists.size() << " name lists loaded.";
}

void CK3::NameListLoader::loadNameLists(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::NameListLoader::registerKeys()
{
	registerRegex("@.*", commonItems::ignoreItem);
	registerRegex(commonItems::catchallRegex, [this](const std::string& listName, std::istream& theStream) {
		const NameList nameList(theStream);
		if (nameList.getMaleNames().empty() && nameList.getFemaleNames().empty())
			return;
		auto name = listName;
		if (name.starts_with("name_list_"))
			name = name.substr(10);
		nameLists[name] = nameList; // The later file wins, as CK3 would have it.
	});
}

void CK3::NameListLoader::localizeNames(const LocalizationLoader& localizationLoader)
{
	std::set<std::string> names;
	for (const auto& nameList: nameLists | std::views::values)
	{
		names.insert(nameList.getMaleNames().begin(), nameList.getMaleNames().end());
		names.insert(nameList.getFemaleNames().begin(), nameList.getFemaleNames().end());
	}
	for (const auto& name: names)
		if (const auto& block = localizationLoader.getLocalizedNames(name); block)
			nameLocalizations[name] = *block;
	Log(LogLevel::Info) << "<> " << nameLocalizations.size() << " of " << names.size() << " names localized.";
}

std::optional<CK3::NameList> CK3::NameListLoader::getNameList(const std::string& name) const
{
	if (const auto& listItr = nameLists.find(name); listItr != nameLists.end())
		return listItr->second;
	return std::nullopt;
}
