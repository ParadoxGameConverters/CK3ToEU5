#ifndef EU5_REGIONMANAGER_H
#define EU5_REGIONMANAGER_H
#include "Area.h"
#include "Continent.h"
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include "Province.h"
#include "Region.h"
#include "SuperRegion.h"

/* in_game/map_data/definitions.txt nests the whole world: continent > superregion > region > area > province > location.
 * We keep the tree as parsed, and on top of it an index from every location to its parents, as we ask "where is this?" a lot
 * more often than "what's in there?".
 */

namespace EU5
{
class RegionManager: commonItems::parser
{
  public:
	void loadRegions(const commonItems::ModFilesystem& modFS);
	void loadRegions(std::istream& theStream); // for testing

	[[nodiscard]] bool locationIsInRegion(const std::string& location, const std::string& regionName) const;
	[[nodiscard]] bool regionNameIsValid(const std::string& regionName) const;
	[[nodiscard]] bool locationIsValid(const std::string& location) const { return locationParents.contains(location); }

	[[nodiscard]] std::optional<std::string> getParentProvinceName(const std::string& location) const;
	[[nodiscard]] std::optional<std::string> getParentAreaName(const std::string& location) const;
	[[nodiscard]] std::optional<std::string> getParentRegionName(const std::string& location) const;
	[[nodiscard]] std::optional<std::string> getParentSuperRegionName(const std::string& location) const;
	[[nodiscard]] std::optional<std::string> getParentContinentName(const std::string& location) const;

	[[nodiscard]] const auto& getLocationParents() const { return locationParents; }
	[[nodiscard]] std::set<std::string> getLocationsInProvince(const std::string& provinceName) const;

  private:
	struct Parents
	{
		std::string province;
		std::string area;
		std::string region;
		std::string superRegion;
		std::string continent;
	};

	void registerKeys();
	void indexContinent(const std::string& continentName, const Continent& continent);

	std::map<std::string, std::shared_ptr<Province>> provinces;
	std::map<std::string, std::shared_ptr<Area>> areas;
	std::map<std::string, std::shared_ptr<Region>> regions;
	std::map<std::string, std::shared_ptr<SuperRegion>> superRegions;
	std::map<std::string, std::shared_ptr<Continent>> continents;

	std::map<std::string, Parents> locationParents;
};
} // namespace EU5

#endif // EU5_REGIONMANAGER_H
