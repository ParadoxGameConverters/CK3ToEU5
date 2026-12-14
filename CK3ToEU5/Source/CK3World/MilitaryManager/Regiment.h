#ifndef CK3_REGIMENT_H
#define CK3_REGIMENT_H
#include "Parser.h"
#include <optional>

/* A regiment, from the save's army_regiments: the army it belongs to, and how many men it has right now (cached={ current=... }). */

namespace CK3
{
class Regiment: commonItems::parser
{
  public:
	explicit Regiment(std::istream& theStream);

	[[nodiscard]] const auto& getArmyID() const { return armyID; }
	[[nodiscard]] auto getMen() const { return men; }

  private:
	void registerKeys();

	parser cachedParser;

	std::optional<long long> armyID;
	int men = 0;
};
} // namespace CK3

#endif // CK3_REGIMENT_H
