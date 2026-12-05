#ifndef CK3_CONFEDERATION_H
#define CK3_CONFEDERATION_H
#include "Color.h"
#include "Parser.h"
#include <map>
#include <optional>
#include <vector>

/* confederation_manager={ database={
 *    0={ type=house_bloc_ceremony name="Matsudono Bloc" leader=12293 houses={ 12293 5455 } color=rgb { 163 61 60 } coat_of_arms=4225 }
 *    5={ type=lombard_league name="Lombard League" members={ 56063 61764 } color=rgb { 54 167 156 } coat_of_arms=38248 strong=56063 } } }
 *
 * Nomadic confederations and leagues list member characters; house blocs list houses and a leader house.
 * What to do with them (merge into one country or not) is for the EU5 side and the configuration to decide.
 */

namespace CK3
{
class Character;
class CoatOfArms;
class House;
class Confederation: commonItems::parser
{
  public:
	using commonItems::parser::foundScalar;
	Confederation() = default;
	Confederation(std::istream& theStream, long long theID, const commonItems::Color::Factory& colorFactory);

	[[nodiscard]] auto getID() const { return ID; }
	[[nodiscard]] const auto& getType() const { return type; }
	[[nodiscard]] const auto& getName() const { return name; }
	[[nodiscard]] const auto& getColor() const { return color; }
	[[nodiscard]] const auto& getCoatID() const { return coatID; }
	[[nodiscard]] const auto& getLeaderID() const { return leaderID; } // a house, for house blocs.
	[[nodiscard]] const auto& getMemberIDs() const { return memberIDs; }
	[[nodiscard]] const auto& getHouseIDs() const { return houseIDs; }
	[[nodiscard]] bool isHouseBloc() const { return type.starts_with("house_bloc_"); }

	// linked data
	[[nodiscard]] const auto& getMembers() const { return members; }
	[[nodiscard]] const auto& getHouses() const { return houses; }
	[[nodiscard]] const auto& getLeaderHouse() const { return leaderHouse; }
	[[nodiscard]] const auto& getCoat() const { return coat; }

	void setMembers(const std::map<long long, std::shared_ptr<Character>>& theMembers) { members = theMembers; }
	void setHouses(const std::map<long long, std::shared_ptr<House>>& theHouses) { houses = theHouses; }
	void setLeaderHouse(const std::shared_ptr<House>& theHouse) { leaderHouse = theHouse; }
	void setCoat(const std::shared_ptr<CoatOfArms>& theCoat) { coat = theCoat; }

  private:
	void registerKeys(const commonItems::Color::Factory& colorFactory);

	long long ID = 0;
	std::string type;
	std::string name;
	std::optional<commonItems::Color> color;
	std::optional<long long> coatID;
	std::optional<long long> leaderID;
	std::vector<long long> memberIDs;
	std::vector<long long> houseIDs;

	std::map<long long, std::shared_ptr<Character>> members;
	std::map<long long, std::shared_ptr<House>> houses;
	std::shared_ptr<House> leaderHouse;
	std::shared_ptr<CoatOfArms> coat;
};
} // namespace CK3

#endif // CK3_CONFEDERATION_H
