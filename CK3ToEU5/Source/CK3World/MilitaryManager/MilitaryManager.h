#ifndef CK3_MILITARY_MANAGER_H
#define CK3_MILITARY_MANAGER_H
#include "Date.h"
#include "Parser.h"
#include "War.h"
#include <map>
#include <set>
#include <vector>

/* Who is at war and how many men they have raised. CK3 keeps raised men in army_regiments, each regiment belonging to an army,
 * each army to a unit on the map, and the unit to its owner. Wars list their participants on both sides.
 * Relations hold alliances and truces between characters. Opinions hold their rivalries, friendships and grudges.
 * Every link may be broken in a damaged save; whatever doesn't link up is simply not counted.
 */

namespace CK3
{
class Opinion;
class Relation;
class MilitaryManager: commonItems::parser
{
  public:
	MilitaryManager() = default;

	void loadUnits(std::istream& theStream);		// the save's "units"
	void loadArmies(std::istream& theStream);		// the save's "armies"
	void loadWars(std::istream& theStream);		// the save's "wars"
	void loadRelations(std::istream& theStream); // the save's "relations"
	void loadOpinions(std::istream& theStream);	// the save's "opinions"

	[[nodiscard]] const auto& getBelligerents() const { return belligerents; } // character IDs fighting in active wars.
	[[nodiscard]] int getRaisedMen(long long characterID) const;					// men in the field under this character's banners.
	[[nodiscard]] bool isAtWar(long long characterID) const { return belligerents.contains(characterID); }
	[[nodiscard]] const auto& getWars() const { return wars; }
	[[nodiscard]] const auto& getAlliances() const { return alliances; }						 // (lower, higher) character ID pairs
	[[nodiscard]] const auto& getTruces() const { return truces; }								 // (lower, higher) -> when it ends
	[[nodiscard]] const auto& getScriptedRelations() const { return scriptedRelations; } // (owner, target) -> rival, friend, grudge...

  private:
	void registerUnitKeys();
	void registerArmyKeys();
	void registerWarKeys();
	void registerRelationKeys();
	void registerOpinionKeys();
	void addRelation(const Relation& relation);
	void addOpinion(const Opinion& opinion);

	parser regimentsParser;
	parser armiesParser;
	parser warsParser;

	std::map<long long, long long> unitOwners; // unit -> character
	std::map<long long, long long> armyUnits;	 // army -> unit
	std::map<long long, int> armyMen;			 // army -> men in its regiments
	std::set<long long> belligerents;
	std::vector<War> wars;
	std::set<std::pair<long long, long long>> alliances;
	std::map<std::pair<long long, long long>, date> truces;
	std::map<std::pair<long long, long long>, std::set<std::string>> scriptedRelations;
};
} // namespace CK3

#endif // CK3_MILITARY_MANAGER_H
