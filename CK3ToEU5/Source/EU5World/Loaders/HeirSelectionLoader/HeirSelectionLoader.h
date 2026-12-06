#ifndef EU5_HEIR_SELECTION_LOADER_H
#define EU5_HEIR_SELECTION_LOADER_H
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <set>
#include <string>

/* EU5's heir selections, from in_game/common/heir_selections. We only care which of them pick no heir of the ruler's blood:
 * theocratic_elective, papal_election and such carry custom_tags = { empty_heir_religion_law }, and with them the only legal
 * heir_religion_law is heir_special_succession. Everyone else may not have that one.
 */

namespace EU5
{
class HeirSelectionLoader: commonItems::parser
{
  public:
	void loadHeirSelections(const commonItems::ModFilesystem& modFS);
	void loadHeirSelections(std::istream& theStream);

	[[nodiscard]] const auto& getHeirSelections() const { return heirSelections; }
	[[nodiscard]] bool hasSpecialSuccession(const std::string& heirSelection) const { return specialSuccessions.contains(heirSelection); }

  private:
	void registerKeys();

	std::set<std::string> heirSelections;
	std::set<std::string> specialSuccessions; // those with the empty_heir_religion_law tag
};
} // namespace EU5

#endif // EU5_HEIR_SELECTION_LOADER_H
