#ifndef CK3_UNIT_H
#define CK3_UNIT_H
#include "Parser.h"
#include <optional>

/* A unit on the map, from the save's units. We need its owner, a character. */

namespace CK3
{
class Unit: commonItems::parser
{
  public:
	explicit Unit(std::istream& theStream);

	[[nodiscard]] const auto& getOwnerID() const { return ownerID; }

  private:
	void registerKeys();

	std::optional<long long> ownerID;
};
} // namespace CK3

#endif // CK3_UNIT_H
