#ifndef CK3_NAME_LIST_NAMES_H
#define CK3_NAME_LIST_NAMES_H
#include "Parser.h"
#include <vector>

/* A list of names, plain ( { Abo Adalbert } ) or in weighted groups ( { 10 = { Ada } 5 = { Bertha } } ). We want the names, not the
 * weights.
 */

namespace CK3
{
class NameListNames: commonItems::parser
{
  public:
	explicit NameListNames(std::istream& theStream);

	[[nodiscard]] const auto& getNames() const { return names; }

  private:
	void registerKeys();
	void addName(const std::string& name);

	std::vector<std::string> names;
};
} // namespace CK3

#endif // CK3_NAME_LIST_NAMES_H
