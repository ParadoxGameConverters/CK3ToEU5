#ifndef CK3_LOCALIZATION_LOADER_H
#define CK3_LOCALIZATION_LOADER_H
#include "ModLoader/ModFilesystem.h"
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>

/* CK3 keeps localization in localization/<language>/ and its subfolders, in all the languages it ships with (english, french,
 * german, japanese, korean, polish, russian, simp_chinese, spanish). We don't trust folder names but read the language from each
 * file's l_language: header. Anything in a "replace" folder overrides what was there before, otherwise the first word wins.
 *
 * CK3 texts are full of $nested_keys$ and #markup formatting#. getText* calls hand out the raw text; getLocalized* calls
 * unravel the nesting and strip the markup, which is what you want for anything that ends up as a name in EU5.
 */

namespace CK3
{
class LocalizationLoader
{
  public:
	LocalizationLoader() = default;

	void loadLocalizations(const commonItems::ModFilesystem& modFS);
	void loadLocalizations(std::istream& theStream);
	void loadLocalizationsWithReplace(std::istream& theStream);

	[[nodiscard]] std::optional<std::map<std::string, std::string>> getTextInEachLanguage(const std::string& key) const;
	[[nodiscard]] std::optional<std::string> getTextForKey(const std::string& key, const std::string& language) const;
	[[nodiscard]] std::optional<std::map<std::string, std::string>> getLocalizedNames(const std::string& key) const; // language -> clean text
	[[nodiscard]] std::optional<std::string> getLocalizedName(const std::string& key, const std::string& language) const;
	[[nodiscard]] auto size() const { return localizations.size(); }

	[[nodiscard]] static std::string cleanLocMarkups(const std::string& text); // "#EMP Foo#!" -> "Foo"

  private:
	void readFromFile(const std::filesystem::path& fileName, bool replace);
	void readFromStream(std::istream& theStream, bool replace);
	[[nodiscard]] std::string unravelNestedLocs(const std::string& text, const std::string& language, int depth) const;

	[[nodiscard]] static std::optional<std::string> determineLanguageForFile(const std::string& text);
	[[nodiscard]] static std::pair<std::string, std::string> determineKeyLocalisationPair(const std::string& text);
	[[nodiscard]] static std::string removeUTF8BOM(const std::string& text);
	[[nodiscard]] static bool isReplaceFile(const std::filesystem::path& fileName);
	[[nodiscard]] static bool isUselessFile(const std::filesystem::path& fileName);
	[[nodiscard]] static bool hasFolderBelowLocalization(const std::filesystem::path& fileName, const std::set<std::string>& folderNames);

	std::map<std::string, std::map<std::string, std::string>> localizations; // key, map<language, value>
};
} // namespace CK3

#endif // CK3_LOCALIZATION_LOADER_H
