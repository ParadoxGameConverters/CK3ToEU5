#ifndef CK3_BUILDING_H
#define CK3_BUILDING_H
#include "Parser.h"

/* buildings = { database = { 3 = { type = castle_01 ... } } }: a building is its type. The level is in the type's name. */

namespace CK3
{
class Building: commonItems::parser
{
  public:
	explicit Building(std::istream& theStream);

	[[nodiscard]] const auto& getType() const { return type; }

  private:
	void registerKeys();

	std::string type;
};
} // namespace CK3

#endif // CK3_BUILDING_H
