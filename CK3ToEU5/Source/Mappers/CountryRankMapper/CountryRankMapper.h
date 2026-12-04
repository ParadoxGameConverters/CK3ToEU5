#ifndef COUNTRY_RANK_MAPPER_H
#define COUNTRY_RANK_MAPPER_H
#include "Parser.h"
#include <filesystem>
#include <map>

/* CountryRankMapper reads country_rank_map.txt: CK3 title tier (hegemony, empire ... barony) -> EU5 country rank.
 * getTierForTitle() reads the tier off a title name's prefix (h_, e_, k_, d_, c_, b_), so callers holding only a title name
 * can do getEU5CountryRank(*getTierForTitle(name)).
 */

namespace mappers
{
class CountryRankMapper: commonItems::parser
{
  public:
	CountryRankMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> getEU5CountryRank(const std::string& ck3Tier) const;
	[[nodiscard]] static std::optional<std::string> getTierForTitle(const std::string& ck3Title);

  private:
	void registerKeys();

	std::map<std::string, std::string> tierToRankMap;
};
} // namespace mappers

#endif // COUNTRY_RANK_MAPPER_H
