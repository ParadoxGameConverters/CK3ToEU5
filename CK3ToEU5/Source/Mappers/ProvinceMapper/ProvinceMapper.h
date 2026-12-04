#ifndef PROVINCE_MAPPER_H
#define PROVINCE_MAPPER_H
#include "ModLoader/ModLoader.h"
#include "Parser.h"
#include "ProvinceMappingsVersion.h"
#include <filesystem>
#include <map>

/* ProvinceMapper links CK3 barony provinces (IDs from map_data/definition.csv) with EU5 locations (names from
 * in_game/map_data/definitions.txt). Links can be one-to-one, one-to-many or many-to-many. Seas, lakes and wastelands are
 * irrelevant in both games, so many of them aren't in any link and nobody should be surprised to find nothing.
 *
 * Map mods (All Baronies Are Counties, Rajas of Asia ...) change CK3 province IDs, so like CK3ToEU4 we look for
 * configurables/<mod name>_province_mappings.txt first and use that instead of the vanilla file when one of the save's mods has it.
 */

namespace mappers
{
class ProvinceMapper: commonItems::parser
{
  public:
	ProvinceMapper() = default;
	void loadProvinceMappings(const std::filesystem::path& filePath);
	void loadProvinceMappings(std::istream& theStream);

	// configurables/<mod name>_province_mappings.txt for the first mod that has one, otherwise configurables/province_mappings.txt.
	[[nodiscard]] static std::filesystem::path getMappingsFileForMods(const std::filesystem::path& configurablesFolder, const Mods& theMods);

	[[nodiscard]] std::vector<std::string> getEU5Locations(int ck3ProvinceID) const;
	[[nodiscard]] std::vector<int> getCK3Provinces(const std::string& eu5Location) const;
	[[nodiscard]] const auto& getMappings() const { return mappings; }

  private:
	void registerKeys();
	void createMappings();

	std::map<int, std::vector<std::string>> CK3ToEU5LocationMap;
	std::map<std::string, std::vector<int>> EU5ToCK3ProvinceMap;
	std::vector<ProvinceMapping> mappings;
};
} // namespace mappers

#endif // PROVINCE_MAPPER_H
