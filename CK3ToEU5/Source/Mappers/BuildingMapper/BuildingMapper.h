#ifndef BUILDING_MAPPER_H
#define BUILDING_MAPPER_H
#include "BuildingMapping.h"
#include "Parser.h"
#include <filesystem>

/* BuildingMapper reads building_map.txt. We get a CK3 building as it sits in the save (castle_training_grounds_3), cut the level
 * off, and walk the links top to bottom: the first link whose pattern fits the family (or, failing that, the full name - some
 * CK3 buildings end in digits that aren't levels) and whose min_level the building reaches wins.
 *
 * A building mapped to "none", or matching nothing at all, doesn't convert: getEU5Building() gives nullopt for both.
 */

namespace mappers
{
class BuildingMapper: commonItems::parser
{
  public:
	BuildingMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> getEU5Building(const std::string& ck3Building) const;

	// castle_training_grounds_3 -> {castle_training_grounds, 3}. No numeric suffix means level 1.
	[[nodiscard]] static std::pair<std::string, int> splitLevel(const std::string& ck3Building);

	[[nodiscard]] const auto& getMappings() const { return mappings; }

  private:
	void registerKeys();

	std::vector<BuildingMapping> mappings;
};
} // namespace mappers

#endif // BUILDING_MAPPER_H
