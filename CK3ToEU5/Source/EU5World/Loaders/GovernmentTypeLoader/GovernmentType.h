#ifndef EU5_GOVERNMENT_TYPE_H
#define EU5_GOVERNMENT_TYPE_H
#include "Parser.h"
#include <set>
#include <string>

/* tribe = { ... heir_selection = tribal_oldest_male heir_selection = tanistry_elective ... }: a government type, and how its rulers may
 * be succeeded.
 */

namespace EU5
{
class GovernmentType: commonItems::parser
{
  public:
	explicit GovernmentType(std::istream& theStream);

	[[nodiscard]] const auto& getHeirSelections() const { return heirSelections; }

  private:
	void registerKeys();

	std::set<std::string> heirSelections;
};
} // namespace EU5

#endif // EU5_GOVERNMENT_TYPE_H
