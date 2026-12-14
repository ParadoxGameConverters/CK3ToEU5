#include "CK3LocalizationLoader.h"
#include "Log.h"
#include <cctype>
#include <filesystem>
#include <fstream>
#include <set>
namespace fs = std::filesystem;

bool CK3::LocalizationLoader::hasFolderBelowLocalization(const fs::path& fileName, const std::set<std::string>& folderNames)
{
	// Only folders below "localization" count. Above it, a Steam library or a mod may be called anything, "replace" included.
	auto belowLocalization = false;
	for (const auto& component: fileName.parent_path())
	{
		if (belowLocalization && folderNames.contains(component.string()))
			return true;
		if (component == "localization")
			belowLocalization = true;
	}
	return false;
}

void CK3::LocalizationLoader::loadLocalizations(const commonItems::ModFilesystem& modFS)
{
	std::vector<fs::path> replaceFiles;

	// First read from all regular files, but do not replace localizations. Earlier word wins.
	for (const auto& file: modFS.GetAllFilesInFolderRecursive("localization"))
	{
		if (file.extension() != ".yml" || isUselessFile(file))
			continue;
		if (isReplaceFile(file))
		{
			replaceFiles.emplace_back(file);
			continue;
		}
		readFromFile(file, false);
	}

	// Next, read from all files in replace folders to override existing localizations.
	for (const auto& file: replaceFiles)
		readFromFile(file, true);

	Log(LogLevel::Info) << "<> " << localizations.size() << " localization keys loaded.";
}

void CK3::LocalizationLoader::loadLocalizations(std::istream& theStream)
{
	readFromStream(theStream, false);
}

void CK3::LocalizationLoader::loadLocalizationsWithReplace(std::istream& theStream)
{
	readFromStream(theStream, true);
}

void CK3::LocalizationLoader::readFromFile(const fs::path& fileName, const bool replace)
{
	std::ifstream locFile(fileName);
	if (!locFile.is_open())
	{
		Log(LogLevel::Warning) << "Could not open " << fileName.string() << " for reading. Skipping.";
		return;
	}
	readFromStream(locFile, replace);
	locFile.close();
}

void CK3::LocalizationLoader::readFromStream(std::istream& theStream, const bool replace)
{
	std::string line;
	std::optional<std::string> language;

	// First proper line is the language, like "l_english:". We'll forgive a comment or an empty line or two before it.
	while (std::getline(theStream, line))
	{
		line = removeUTF8BOM(line);
		const auto firstChar = line.find_first_not_of(" \t\r");
		if (firstChar == std::string::npos || line[firstChar] == '#')
			continue;
		language = determineLanguageForFile(line.substr(firstChar));
		break;
	}
	if (!language)
		return;

	while (std::getline(theStream, line))
	{
		const auto [key, value] = determineKeyLocalisationPair(line);
		if (key.empty() || value.empty())
			continue;

		if (replace)
			localizations[key][*language] = value;
		else
			localizations[key].emplace(*language, value); // this will fail if the language already has this key
	}
}

std::optional<std::map<std::string, std::string>> CK3::LocalizationLoader::getTextInEachLanguage(const std::string& key) const
{
	const auto& keyFindIter = localizations.find(key);
	if (keyFindIter == localizations.end())
		return std::nullopt;
	return keyFindIter->second;
}

std::optional<std::string> CK3::LocalizationLoader::getTextForKey(const std::string& key, const std::string& language) const
{
	const auto& keyFindIter = localizations.find(key);
	if (keyFindIter == localizations.end())
		return std::nullopt;

	const auto& locMap = keyFindIter->second;
	if (locMap.contains(language))
		return locMap.at(language);
	if (locMap.contains("english"))
		return locMap.at("english");

	// If we don't have anything but korean, we might as well not respond.
	return std::nullopt;
}

std::optional<std::map<std::string, std::string>> CK3::LocalizationLoader::getLocalizedNames(const std::string& key) const
{
	const auto& rawTexts = getTextInEachLanguage(key);
	if (!rawTexts)
		return std::nullopt;

	std::map<std::string, std::string> cleanTexts;
	for (const auto& [language, text]: *rawTexts)
		cleanTexts.emplace(language, cleanLocMarkups(unravelNestedLocs(text, language, 0)));
	return cleanTexts;
}

std::optional<std::string> CK3::LocalizationLoader::getLocalizedName(const std::string& key, const std::string& language) const
{
	const auto& rawText = getTextForKey(key, language);
	if (!rawText)
		return std::nullopt;
	return cleanLocMarkups(unravelNestedLocs(*rawText, language, 0));
}

std::string CK3::LocalizationLoader::unravelNestedLocs(const std::string& text, const std::string& language, const int depth) const
{
	// "$k_england$ and $k_france$" -> "England and France". $key|U$ carries formatting we can't do anything with, so we drop it.
	if (depth > 10)
		return text; // Keys that name each other in a circle would never end.

	const auto openPos = text.find('$');
	if (openPos == std::string::npos)
		return text;
	const auto closePos = text.find('$', openPos + 1);
	if (closePos == std::string::npos)
		return text;

	auto nestedKey = text.substr(openPos + 1, closePos - openPos - 1);
	if (const auto pipePos = nestedKey.find('|'); pipePos != std::string::npos)
		nestedKey = nestedKey.substr(0, pipePos);

	std::string replacement;
	if (const auto& nestedText = getTextForKey(nestedKey, language); nestedText)
		replacement = unravelNestedLocs(*nestedText, language, depth + 1);
	else
		replacement = nestedKey; // No such key. Its bare name reads better than a leftover $key$.

	return text.substr(0, openPos) + replacement + unravelNestedLocs(text.substr(closePos + 1), language, depth + 1);
}

std::string CK3::LocalizationLoader::cleanLocMarkups(const std::string& text)
{
	// Locmarks come in two styles: #SOMETHING with a whitespace behind it opens one, and a #! closes it. We rip both out.
	std::string cleanText;
	for (size_t pos = 0; pos < text.size(); ++pos)
	{
		if (text[pos] != '#')
		{
			cleanText += text[pos];
			continue;
		}
		if (pos + 1 >= text.size())
			break; // A # that ends the text opens nothing.
		if (text[pos + 1] == '!')
		{
			++pos;
			continue;
		}
		if (std::isspace(static_cast<unsigned char>(text[pos + 1])))
			continue; // A # before a space is no mark; only the # goes.

		// #EMP and similar - skip until the whitespace that ends the mark, and the whitespace too.
		const auto endPos = text.find_first_of(" \t", pos + 1);
		if (endPos == std::string::npos)
			return text; // A mark that never ends is no mark: the text stays as it was.
		pos = endPos;
	}
	return cleanText;
}

std::optional<std::string> CK3::LocalizationLoader::determineLanguageForFile(const std::string& text)
{
	if (text.size() < 2 || text[0] != 'l' || text[1] != '_')
		return std::nullopt;

	const size_t beginPos = 2;
	const auto endPos = text.find(':', beginPos);
	if (endPos == std::string::npos || endPos == beginPos)
		return std::nullopt;

	return text.substr(beginPos, endPos - beginPos);
}

std::pair<std::string, std::string> CK3::LocalizationLoader::determineKeyLocalisationPair(const std::string& text)
{
	std::pair<std::string, std::string> blankReturn;

	const auto keyBeginPos = text.find_first_not_of(" \t");
	if (keyBeginPos == std::string::npos || text[keyBeginPos] == '#')
		return blankReturn;

	const auto keyEndPos = text.find_first_of(':', keyBeginPos + 1);
	if (keyEndPos == std::string::npos)
		return blankReturn;

	// Keys have no spaces or quotes in them. A line whose "key" does is a text with a colon in it, not a localization.
	const auto key = text.substr(keyBeginPos, keyEndPos - keyBeginPos);
	if (key.find_first_of(" \t\"") != std::string::npos)
		return blankReturn;

	const auto quotePos = text.find_first_of('"', keyEndPos);
	if (quotePos == std::string::npos)
		return blankReturn;

	const auto localizationEndPos = text.find_last_of('"');
	if (localizationEndPos == quotePos)
		return blankReturn; // A single quote: the value never ends, and the line can't be trusted.

	return std::make_pair(key, text.substr(quotePos + 1, localizationEndPos - quotePos - 1));
}

std::string CK3::LocalizationLoader::removeUTF8BOM(const std::string& text)
{
	if (text.size() >= 3 && text[0] == '\xEF' && text[1] == '\xBB' && text[2] == '\xBF')
		return text.substr(3);
	return text;
}

bool CK3::LocalizationLoader::isReplaceFile(const fs::path& fileName)
{
	return hasFolderBelowLocalization(fileName, {"replace"});
}

bool CK3::LocalizationLoader::isUselessFile(const fs::path& fileName)
{
	// Event texts, credits and tutorials are a good chunk of CK3's localization, in nine languages, and we have no use for a single
	// line of them. Not really worth the RAM.
	return hasFolderBelowLocalization(fileName, {"event_localization", "credits", "tutorial", "load_tips"});
}
