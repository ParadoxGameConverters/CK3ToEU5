#ifndef CK3_VARIABLE_MANAGER_H
#define CK3_VARIABLE_MANAGER_H
#include "Parser.h"
#include <map>
#include <set>

/* variables={ data={ { flag=seljuk_invasion_happened data={ type=boolean identity=1 } } ... }
 *             list={ { name="pam_buried_saint_poi_list" item={ type=prov identity=2575 } } ... } }
 *
 * Global game variables. A variable is set when it's in here, so we keep their names (and what kind of thing they hold).
 * Lists are kept by name only. CK3ToEU4 loaded these and never used them; EU5 events may find them handy.
 */

namespace CK3
{
class VariableManager: commonItems::parser
{
  public:
	VariableManager() = default;

	void loadVariables(std::istream& theStream);

	[[nodiscard]] const auto& getVariables() const { return variables; } // name -> type (boolean, char, prov, value...)
	[[nodiscard]] const auto& getLists() const { return lists; }
	[[nodiscard]] bool isSet(const std::string& variable) const { return variables.contains(variable); }

  private:
	void registerKeys();

	std::map<std::string, std::string> variables;
	std::set<std::string> lists;
};
} // namespace CK3

#endif // CK3_VARIABLE_MANAGER_H
