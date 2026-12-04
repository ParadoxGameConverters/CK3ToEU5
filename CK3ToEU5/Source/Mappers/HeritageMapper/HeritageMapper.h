#ifndef HERITAGE_MAPPER_H
#define HERITAGE_MAPPER_H
#include "Parser.h"
#include <filesystem>
#include <map>

/* HeritageMapper reads cultureGroups_map.txt: which EU5 culture groups a dynamic (converter-generated) culture joins, by its CK3
 * heritage. EU5 cultures sit in several groups at once, so one heritage gives a list, more specific group first.
 */

namespace mappers
{
class HeritageMapper: commonItems::parser
{
  public:
	HeritageMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	// Empty when the heritage is unknown or deliberately groupless.
	[[nodiscard]] std::vector<std::string> getEU5CultureGroups(const std::string& ck3Heritage) const;

  private:
	void registerKeys();

	std::map<std::string, std::vector<std::string>> heritageToGroups;
};
} // namespace mappers

#endif // HERITAGE_MAPPER_H
