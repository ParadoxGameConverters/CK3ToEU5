#ifndef CK3_NAME_LIST_H
#define CK3_NAME_LIST_H
#include "Parser.h"
#include <vector>

/* name_list_saxon = { male_names = { Abo Adalbert } female_names = { 10 = { Ada } 5 = { Bertha } } ... }
 * The names a culture gives its children, as localization keys.
 */

namespace CK3
{
class NameList: commonItems::parser
{
  public:
	NameList() = default;
	explicit NameList(std::istream& theStream);

	[[nodiscard]] const auto& getMaleNames() const { return maleNames; }
	[[nodiscard]] const auto& getFemaleNames() const { return femaleNames; }

  private:
	void registerKeys();

	std::vector<std::string> maleNames;
	std::vector<std::string> femaleNames;
};
} // namespace CK3

#endif // CK3_NAME_LIST_H
