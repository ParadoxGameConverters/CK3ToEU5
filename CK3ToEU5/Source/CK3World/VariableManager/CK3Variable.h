#ifndef CK3_VARIABLE_H
#define CK3_VARIABLE_H
#include "Parser.h"

/* { flag=seljuk_invasion_happened data={ type=boolean identity=1 } } is a variable,
 * { name="pam_buried_saint_poi_list" item={ type=prov identity=2575 } } an item of a list.
 */

namespace CK3
{
class Variable: commonItems::parser
{
  public:
	explicit Variable(std::istream& theStream);

	[[nodiscard]] const auto& getFlag() const { return flag; }
	[[nodiscard]] const auto& getType() const { return type; }
	[[nodiscard]] const auto& getName() const { return name; }

  private:
	void registerKeys();

	parser dataParser;

	std::string flag;
	std::string type;
	std::string name;
};
} // namespace CK3

#endif // CK3_VARIABLE_H
