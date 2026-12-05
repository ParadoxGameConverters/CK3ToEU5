#ifndef EU5_BUILDING_TYPE_LOADER_H
#define EU5_BUILDING_TYPE_LOADER_H
#include "LocationPotential.h"
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <map>
#include <set>
#include <string>

/* Where EU5 lets a building stand, from in_game/common/building_types. A building says rural_settlement, town, city (and
 * megalopolis) = yes or no. Only a "no" forbids: vanilla's own setup puts cathedrals, which say only city = yes, in towns and
 * countryside alike, and the game takes it. A village_granary (town = no, city = no) in a town it does not. Neither does it take
 * a farming_village, which says rural_settlement = yes and nothing of towns and cities: such a building is rural only.
 * Then a building's location_potential may want iron, hills or a coast; see LocationPotential.
 */

namespace EU5
{
class BuildingTypeLoader: commonItems::parser
{
  public:
	void loadBuildingTypes(const commonItems::ModFilesystem& modFS);
	void loadBuildingTypes(std::istream& theStream);

	// rank as a location has it: rural_settlement, town, city. A building EU5 doesn't know may stand nowhere.
	[[nodiscard]] bool isAllowed(const std::string& building, const std::string& rank) const;
	[[nodiscard]] const auto& getForbiddenRanks() const { return forbiddenRanks; }
	// Only a sure no from its location_potential rules a building out; one without a potential stands anywhere.
	[[nodiscard]] bool isRuledOut(const std::string& building, const LocationFacts& facts) const;

  private:
	void registerKeys();

	std::map<std::string, std::set<std::string>> forbiddenRanks; // building -> ranks it says no to
	std::map<std::string, std::string> potentials;					 // building -> its location_potential block
};
} // namespace EU5

#endif // EU5_BUILDING_TYPE_LOADER_H
