#ifndef CK3_MILITARY_MANAGER_H
#define CK3_MILITARY_MANAGER_H
#include <istream>
#include <map>
#include <set>

/* Who is at war and how many men they have raised. CK3 keeps raised men in army_regiments, each regiment belonging to an army,
 * each army to a unit on the map, and the unit to its owner. Wars list their participants on both sides.
 * Every link may be broken in a damaged save; whatever doesn't link up is simply not counted.
 */

namespace CK3
{
class MilitaryManager
{
  public:
	MilitaryManager() = default;

	void loadUnits(std::istream& theStream);	// the save's "units"
	void loadArmies(std::istream& theStream); // the save's "armies"
	void loadWars(std::istream& theStream);	// the save's "wars"

	[[nodiscard]] const auto& getBelligerents() const { return belligerents; } // character IDs fighting in active wars.
	[[nodiscard]] int getRaisedMen(long long characterID) const;					// men in the field under this character's banners.
	[[nodiscard]] bool isAtWar(long long characterID) const { return belligerents.contains(characterID); }

  private:
	std::map<long long, long long> unitOwners; // unit -> character
	std::map<long long, long long> armyUnits;	 // army -> unit
	std::map<long long, int> armyMen;			 // army -> men in its regiments
	std::set<long long> belligerents;
};
} // namespace CK3

#endif // CK3_MILITARY_MANAGER_H
