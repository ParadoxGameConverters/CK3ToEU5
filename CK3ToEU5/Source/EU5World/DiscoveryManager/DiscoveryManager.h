#ifndef EU5_DISCOVERY_MANAGER_H
#define EU5_DISCOVERY_MANAGER_H
#include "Configuration.h"
#include "Discovery.h"
#include "RegionManager/RegionManager.h"
#include "VanillaSetupLoader/VanillaCountry.h"
#include <map>
#include <set>
#include <string>

/* Who knows the lands CK3 knew? The fronter's discoveredBy option decides.
 *
 * Vanilla: a CK3 realm knows what the vanilla country that held its capital in 1337 knew. If nobody held it (or the capital is
 * gone), it knows what all vanilla owners of its lands knew together. Countries outside CK3's map keep their own as they are.
 * Dynamic: on top of that, every CK3 realm knows every region CK3's map touches. Basically, everyone in scope.
 * Either way, a realm knows the areas of its own lands: EU5 won't have a country that doesn't know where its capital is.
 *
 * We need vanilla's owners from before CK3's lands are cut out of the vanilla setup, so load this first.
 */

namespace EU5
{
class DiscoveryManager
{
  public:
	void loadVanillaDiscovery(const std::map<std::string, VanillaCountry>& vanillaCountries);
	void loadCK3Map(const std::set<std::string>& convertedLocations, const RegionManager& regionManager);

	[[nodiscard]] Discovery getDiscovery(const std::set<std::string>& locations, const std::string& capital, Configuration::DISCOVEREDBY discoveredBy) const;

	[[nodiscard]] const auto& getCK3Regions() const { return ck3Regions; }

  private:
	[[nodiscard]] Discovery getVanillaOwnersDiscovery(const std::string& location) const;

	std::map<std::string, std::string> vanillaOwners;	  // location -> tag, as of vanilla 1337
	std::map<std::string, Discovery> vanillaDiscoveries; // tag -> what it knew
	std::set<std::string> ck3Regions;						  // every region CK3's map touches
	std::map<std::string, std::string> locationAreas;	  // CK3's locations -> their areas
};
} // namespace EU5

#endif // EU5_DISCOVERY_MANAGER_H
