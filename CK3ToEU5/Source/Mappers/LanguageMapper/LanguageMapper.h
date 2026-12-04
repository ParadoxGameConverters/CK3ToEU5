#ifndef LANGUAGE_MAPPER_H
#define LANGUAGE_MAPPER_H
#include "Parser.h"
#include <filesystem>
#include <map>

/* LanguageMapper reads language_map.txt: which EU5 language (or dialect) a dynamic culture speaks, by its CK3 language.
 * EU5 hangs names and patronyms off languages, so a dynamic culture without one would be nameless. First link wins.
 */

namespace mappers
{
class LanguageMapper: commonItems::parser
{
  public:
	LanguageMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> getEU5Language(const std::string& ck3Language) const;

  private:
	void registerKeys();

	std::map<std::string, std::string> ck3ToEU5LanguageMap;
};
} // namespace mappers

#endif // LANGUAGE_MAPPER_H
