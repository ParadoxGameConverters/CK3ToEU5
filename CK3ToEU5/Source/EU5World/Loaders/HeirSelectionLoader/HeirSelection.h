#ifndef EU5_HEIR_SELECTION_H
#define EU5_HEIR_SELECTION_H
#include "Parser.h"
#include <set>
#include <string>

/* theocratic_elective = { custom_tags = { empty_heir_religion_law } ... }
 * Whether an heir selection picks no heir of the ruler's blood.
 *
 * cognatic_primogeniture = { allow_female = yes traverse_family_tree = yes sibling_score = { ... desc = "HEIR_SELECTION_MALE_DESC" ... } }
 * And if it goes down the family tree, which of the ruler's children it puts first. EU5 names every part of the score, and we go by
 * those names.
 */

namespace EU5
{
class HeirSelection: commonItems::parser
{
  public:
	explicit HeirSelection(std::istream& theStream);

	[[nodiscard]] auto hasSpecialSuccession() const { return specialSuccession; }
	// The ruler's children inherit by age, and maybe by sex. Not by skill, appointment or anything else we can't foresee.
	[[nodiscard]] bool isHereditary() const;
	[[nodiscard]] bool isAllowed(bool female) const { return female ? allowFemale : allowMale; }
	[[nodiscard]] bool prefersMales() const { return siblingScores.contains("HEIR_SELECTION_MALE_DESC"); }
	[[nodiscard]] bool prefersYounger() const { return siblingScores.contains("HEIR_SELECTION_YOUNGER_HEIR_DESC"); }

  private:
	void registerKeys();

	bool specialSuccession = false; // custom_tags = { empty_heir_religion_law }
	bool traverseFamilyTree = false;
	bool allowChildren = false; // EU5's defaults: grown men, unless the heir selection says otherwise.
	bool allowFemale = false;
	bool allowMale = true;
	std::set<std::string> siblingScores; // HEIR_SELECTION_MALE_DESC, HEIR_SELECTION_OLDER_HEIR_DESC...
};
} // namespace EU5

#endif // EU5_HEIR_SELECTION_H
