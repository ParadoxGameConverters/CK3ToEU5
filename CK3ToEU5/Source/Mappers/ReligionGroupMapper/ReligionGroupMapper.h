#ifndef RELIGION_GROUP_MAPPER_H
#define RELIGION_GROUP_MAPPER_H
#include "Parser.h"
#include <filesystem>
#include <map>

/* ReligionGroupMapper reads religion_group_map.txt: the EU5 religion group a generated (dynamic) religion goes into. We ask by
 * the faith's CK3 religion first and its religion family second, so christianity_religion can say "christian" while the rest of
 * rf_abrahamic falls back to whatever the family line says.
 */

namespace mappers
{
class ReligionGroupMapper: commonItems::parser
{
  public:
	ReligionGroupMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> getEU5ReligionGroup(const std::string& ck3Religion, const std::string& ck3Family = {}) const;

  private:
	void registerKeys();

	std::map<std::string, std::string> ck3ToEU5GroupMap;
};
} // namespace mappers

#endif // RELIGION_GROUP_MAPPER_H
