#ifndef CK3_DYNASTY_H
#define CK3_DYNASTY_H
#include "Parser.h"
#include <optional>

/* dynasties={ dynasties={ 0={ key=2 prestige={ ... } coat_of_arms_id=1809 dynasty_head=57471 } } }
 *
 * Dynasties carry little: a key, a coat and a head. Their names are on their houses.
 */

namespace CK3
{
class CoatOfArms;
class Character;
class Dynasty: commonItems::parser
{
  public:
	using commonItems::parser::foundScalar;
	Dynasty() = default;
	Dynasty(std::istream& theStream, long long theID);

	[[nodiscard]] auto getID() const { return ID; }
	[[nodiscard]] const auto& getKey() const { return key; }
	[[nodiscard]] const auto& getNameKey() const { return nameKey; } // from common/dynasties: dynn_Fujiwara
	[[nodiscard]] const auto& getCoatID() const { return coatID; }
	[[nodiscard]] const auto& getHeadID() const { return headID; }

	// linked data
	[[nodiscard]] const auto& getCoat() const { return coat; }

	void setCoat(const std::shared_ptr<CoatOfArms>& theCoat) { coat = theCoat; }
	void setNameKey(const std::string& theNameKey) { nameKey = theNameKey; }

  private:
	void registerKeys();

	long long ID = 0;
	std::string key;
	std::string nameKey;
	std::optional<long long> coatID;
	std::optional<long long> headID;

	std::shared_ptr<CoatOfArms> coat;
};
} // namespace CK3

#endif // CK3_DYNASTY_H
