#ifndef CK3_HOUSE_NAME_H
#define CK3_HOUSE_NAME_H
#include "Parser.h"

namespace CK3
{
class HouseName: commonItems::parser
{
  public:
	using commonItems::parser::foundScalar;
	HouseName() = default;
	explicit HouseName(std::istream& theStream);

	[[nodiscard]] const auto& getName() const { return name; }
	[[nodiscard]] const auto& getPrefix() const { return prefix; }

  private:
	void registerKeys();

	std::string name;
	std::string prefix;
};
} // namespace CK3

#endif // CK3_HOUSE_NAME_H
