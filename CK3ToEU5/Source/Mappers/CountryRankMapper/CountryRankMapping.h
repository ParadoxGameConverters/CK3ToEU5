#ifndef COUNTRY_RANK_MAPPING_H
#define COUNTRY_RANK_MAPPING_H
#include "Parser.h"

namespace mappers
{
class CountryRankMapping: commonItems::parser
{
  public:
	CountryRankMapping() = default;
	explicit CountryRankMapping(std::istream& theStream);

	[[nodiscard]] const auto& getEU5Rank() const { return eu5Rank; }
	[[nodiscard]] const auto& getCK3Tiers() const { return ck3Tiers; }

  private:
	void registerKeys();

	std::string eu5Rank;
	std::vector<std::string> ck3Tiers;
};
} // namespace mappers

#endif // COUNTRY_RANK_MAPPING_H
