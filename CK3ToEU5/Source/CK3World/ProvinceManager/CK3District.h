#ifndef CK3_DISTRICT_H
#define CK3_DISTRICT_H
#include "Parser.h"
#include <vector>

/* districts = { database = { 12 = { buildings = { 3 4294967295 } type = castle_holding_district } } }
 * A district and the IDs of the buildings in it. 4294967295 marks an empty slot.
 */

namespace CK3
{
class District: commonItems::parser
{
  public:
	using commonItems::parser::foundScalar;
	District() = default;
	explicit District(std::istream& theStream);

	[[nodiscard]] const auto& getType() const { return type; }
	[[nodiscard]] const auto& getBuildingIDs() const { return buildingIDs; }

  private:
	void registerKeys();

	std::string type;
	std::vector<long long> buildingIDs;
};
} // namespace CK3

#endif // CK3_DISTRICT_H
