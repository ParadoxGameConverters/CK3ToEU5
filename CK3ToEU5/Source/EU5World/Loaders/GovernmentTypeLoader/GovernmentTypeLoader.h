#ifndef EU5_GOVERNMENT_TYPE_LOADER_H
#define EU5_GOVERNMENT_TYPE_LOADER_H
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <map>
#include <set>
#include <string>

/* EU5's government types, from in_game/common/government_types: monarchy, republic, theocracy, steppe_horde, tribe. Each lists the
 * heir selections it may have. A tribe has no partition_inheritance, whatever its CK3 law said.
 */

namespace EU5
{
class GovernmentTypeLoader: commonItems::parser
{
  public:
	void loadGovernmentTypes(const commonItems::ModFilesystem& modFS);
	void loadGovernmentTypes(std::istream& theStream);

	[[nodiscard]] const auto& getGovernmentTypes() const { return governmentTypes; } // name -> its heir selections
	// Of a government type we don't know, or one that lists none, we can't say, so anything goes.
	[[nodiscard]] bool mayHaveHeirSelection(const std::string& governmentType, const std::string& heirSelection) const;

  private:
	void registerKeys();

	std::map<std::string, std::set<std::string>> governmentTypes;
};
} // namespace EU5

#endif // EU5_GOVERNMENT_TYPE_LOADER_H
