#ifndef CK3_ARMY_H
#define CK3_ARMY_H
#include "Parser.h"
#include <optional>

namespace CK3
{
class Army: commonItems::parser
{
  public:
	explicit Army(std::istream& theStream);

	[[nodiscard]] const auto& getUnitID() const { return unitID; }

  private:
	void registerKeys();

	std::optional<long long> unitID;
};
} // namespace CK3

#endif // CK3_ARMY_H
