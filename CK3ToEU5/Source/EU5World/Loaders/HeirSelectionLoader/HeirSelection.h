#ifndef EU5_HEIR_SELECTION_H
#define EU5_HEIR_SELECTION_H
#include "Parser.h"

/* theocratic_elective = { custom_tags = { empty_heir_religion_law } ... }
 * Whether an heir selection picks no heir of the ruler's blood.
 */

namespace EU5
{
class HeirSelection: commonItems::parser
{
  public:
	explicit HeirSelection(std::istream& theStream);

	[[nodiscard]] auto hasSpecialSuccession() const { return specialSuccession; }

  private:
	void registerKeys();

	bool specialSuccession = false; // custom_tags = { empty_heir_religion_law }
};
} // namespace EU5

#endif // EU5_HEIR_SELECTION_H
