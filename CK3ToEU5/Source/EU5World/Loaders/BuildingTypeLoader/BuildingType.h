#ifndef EU5_BUILDING_TYPE_H
#define EU5_BUILDING_TYPE_H
#include "Parser.h"
#include <map>
#include <set>

namespace EU5
{
class BuildingType: commonItems::parser
{
  public:
	explicit BuildingType(std::istream& theStream);

	[[nodiscard]] std::set<std::string> getForbiddenRanks() const;
	[[nodiscard]] const auto& getLocationPotential() const { return locationPotential; }

  private:
	void registerKeys();

	std::map<std::string, std::string> rankAnswers; // rural_settlement, town, city -> yes, no, setup_only
	std::string locationPotential;						// the block, verbatim
};
} // namespace EU5

#endif // EU5_BUILDING_TYPE_H
