#include "NameListLoader.h"
#include "CK3LocalizationLoader/CK3LocalizationLoader.h"
#include "CommonFunctions.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <algorithm>
#include <fstream>
#include <ranges>
#include <set>

namespace
{
// Names come loose (Abo Adalbert) or in weighted groups (10 = { Ada }). The weights mean nothing to EU5, and neither do repeats.
void readNames(std::istream& theStream, std::vector<std::string>& names)
{
	commonItems::parser nameParser;
	nameParser.registerRegex(commonItems::integerRegex, [&names](const std::string& unused, std::istream& groupStream) {
		readNames(groupStream, names);
	});
	nameParser.registerRegex(commonItems::stringRegex, [&names](const std::string& name, std::istream& unused) {
		if (std::ranges::find(names, name) == names.end())
			names.emplace_back(name);
	});
	nameParser.registerRegex(commonItems::quotedStringRegex, [&names](const std::string& name, std::istream& unused) {
		if (const auto& bare = commonItems::remQuotes(name); !bare.empty() && std::ranges::find(names, bare) == names.end())
			names.emplace_back(bare);
	});
	nameParser.parseStream(theStream);
}
} // namespace

void CK3::NameListLoader::loadNameLists(const commonItems::ModFilesystem& modFS)
{
	for (const auto& file: modFS.GetAllFilesInFolder("common/culture/name_lists"))
	{
		if (file.extension() != ".txt")
			continue;
		std::ifstream fileStream(file);
		if (!fileStream.is_open())
		{
			Log(LogLevel::Warning) << "Could not open " << file.string() << ". Its name lists are lost.";
			continue;
		}
		commonItems::absorbBOM(fileStream); // Otherwise the first list of every file carries the BOM in its name and no culture finds it.
		loadNameLists(fileStream);
	}
	Log(LogLevel::Info) << "<> " << nameLists.size() << " name lists loaded.";
}

void CK3::NameListLoader::loadNameLists(std::istream& theStream)
{
	commonItems::parser fileParser;
	fileParser.registerRegex("@.*", commonItems::ignoreItem);
	fileParser.registerRegex(commonItems::catchallRegex, [this](const std::string& listName, std::istream& listStream) {
		NameList nameList;
		commonItems::parser listParser;
		listParser.registerKeyword("male_names", [&nameList](std::istream& namesStream) {
			readNames(namesStream, nameList.maleNames);
		});
		listParser.registerKeyword("female_names", [&nameList](std::istream& namesStream) {
			readNames(namesStream, nameList.femaleNames);
		});
		listParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
		listParser.parseStream(listStream);
		if (nameList.maleNames.empty() && nameList.femaleNames.empty())
			return;
		auto name = listName;
		if (name.starts_with("name_list_"))
			name = name.substr(10);
		nameLists[name] = nameList; // The later file wins, as CK3 would have it.
	});
	fileParser.parseStream(theStream);
}

void CK3::NameListLoader::localizeNames(const LocalizationLoader& localizationLoader)
{
	std::set<std::string> names;
	for (const auto& nameList: nameLists | std::views::values)
	{
		names.insert(nameList.maleNames.begin(), nameList.maleNames.end());
		names.insert(nameList.femaleNames.begin(), nameList.femaleNames.end());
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
