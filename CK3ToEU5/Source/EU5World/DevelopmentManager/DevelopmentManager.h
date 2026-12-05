#ifndef EU5_DEVELOPMENT_MANAGER_H
#define EU5_DEVELOPMENT_MANAGER_H
#include "RegionManager/RegionManager.h"
#include "VanillaSetupLoader/VanillaBlock.h"
#include <map>
#include <string>
#include <vector>

/* EU5 has one development formula for the whole world: every term that fits a location is added together - base, coastal, river,
 * terrain, climate, and region, area, province and location bonuses. We keep vanilla's formula as it is, so that everything outside
 * CK3's map comes out as in vanilla, and pin the places CK3 knew to the development we want them at, with a location term that
 * makes up the difference between that and what vanilla gives their region, area and province.
 *
 * The lay of the land (terrain, climate, rivers, roads, rank) still counts on top, as it does in vanilla. What CK3 tells us
 * replaces only vanilla's guess about how developed a part of the world was.
 */

namespace EU5
{
class DevelopmentManager
{
  public:
	void loadVanillaFormula(const VanillaBlock& formula);

	// What vanilla's region, area, province and location terms give this location.
	[[nodiscard]] double getGeographicDevelopment(const std::string& location, const RegionManager& regionManager) const;

	// Makes region + area + province + location add up to geographicDevelopment for this location.
	void setGeographicDevelopment(const std::string& location, double geographicDevelopment, const RegionManager& regionManager);

	[[nodiscard]] bool isVanilla() const { return locationTerms.empty(); }
	[[nodiscard]] std::vector<std::pair<std::string, std::string>> getFormula() const; // vanilla's terms in order, then ours.

  private:
	[[nodiscard]] double getTerm(const std::string& key) const;
	[[nodiscard]] double getParentsDevelopment(const std::string& location, const RegionManager& regionManager) const; // region + area + province

	std::vector<std::pair<std::string, std::string>> vanillaTerms; // key -> value, as written
	std::map<std::string, double> vanillaValues;							// the same, as numbers
	std::map<std::string, double> locationTerms;							// ours, they replace vanilla's for the same location
};
} // namespace EU5

#endif // EU5_DEVELOPMENT_MANAGER_H
