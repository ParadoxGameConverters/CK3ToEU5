#ifndef EU5_HEIR_SELECTION_LOADER_H
#define EU5_HEIR_SELECTION_LOADER_H
#include "HeirSelection.h"
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <map>
#include <optional>
#include <string>

/* EU5's heir selections, from in_game/common/heir_selections. We care which of them pick no heir of the ruler's blood:
 * theocratic_elective, papal_election and such carry custom_tags = { empty_heir_religion_law }, and with them the only legal
 * heir_religion_law is heir_special_succession. Everyone else may not have that one. And we care which of the ruler's children the
 * hereditary ones pick, as there we need not name the heir ourselves.
 */

namespace EU5
{
class HeirSelectionLoader: commonItems::parser
{
  public:
	void loadHeirSelections(const commonItems::ModFilesystem& modFS);
	void loadHeirSelections(std::istream& theStream);

	[[nodiscard]] const auto& getHeirSelections() const { return heirSelections; }
	[[nodiscard]] std::optional<HeirSelection> getHeirSelection(const std::string& heirSelection) const;
	[[nodiscard]] bool hasSpecialSuccession(const std::string& heirSelection) const;

  private:
	void registerKeys();

	std::map<std::string, HeirSelection> heirSelections;
};
} // namespace EU5

#endif // EU5_HEIR_SELECTION_LOADER_H
