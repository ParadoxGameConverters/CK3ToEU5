#ifndef LOCATION_RANK_MAPPING_H
#define LOCATION_RANK_MAPPING_H
#include "Parser.h"
#include <set>

namespace mappers
{
class LocationRankMapping: commonItems::parser
{
  public:
	LocationRankMapping() = default;
	explicit LocationRankMapping(std::istream& theStream);

	[[nodiscard]] bool match(const std::string& ck3Holding, int buildingLevels, bool isCapital, int prosperity = 0) const;

	[[nodiscard]] const auto& getEU5LocationRank() const { return eu5LocationRank; }
	[[nodiscard]] const auto& getCK3Holdings() const { return ck3Holdings; }
	[[nodiscard]] auto getMinBuildings() const { return minBuildings; }
	[[nodiscard]] auto getMinProsperity() const { return minProsperity; }
	[[nodiscard]] auto isCapitalOnly() const { return capitalOnly; }

  private:
	void registerKeys();

	std::string eu5LocationRank;
	std::set<std::string> ck3Holdings; // Empty means any.
	int minBuildings = 0;
	int minProsperity = 0; // CK3 county prosperity, 0-100
	bool capitalOnly = false;
};
} // namespace mappers

#endif // LOCATION_RANK_MAPPING_H
