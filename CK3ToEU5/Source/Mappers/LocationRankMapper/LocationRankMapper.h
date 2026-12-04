#ifndef LOCATION_RANK_MAPPER_H
#define LOCATION_RANK_MAPPER_H
#include "LocationRankMapping.h"
#include "Parser.h"
#include <filesystem>

/* LocationRankMapper reads location_rank_map.txt: a CK3 barony's holding type, the sum of its building levels and whether it's
 * a realm capital and how prosperous its county is -> EU5 location rank (rural_settlement, town, city). First match wins.
 */

namespace mappers
{
class LocationRankMapper: commonItems::parser
{
  public:
	LocationRankMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> getEU5LocationRank(const std::string& ck3Holding, int buildingLevels, bool isCapital, int prosperity = 0) const;

	[[nodiscard]] const auto& getMappings() const { return mappings; }

  private:
	void registerKeys();

	std::vector<LocationRankMapping> mappings;
};
} // namespace mappers

#endif // LOCATION_RANK_MAPPER_H
