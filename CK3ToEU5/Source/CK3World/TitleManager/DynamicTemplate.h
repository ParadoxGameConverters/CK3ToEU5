#ifndef CK3_DYNAMIC_TEMPLATE_H
#define CK3_DYNAMIC_TEMPLATE_H
#include "Parser.h"

/* dynamic_templates={ { key="x_d_mc_0" tier=duchy dyn=yes } }: the tier of a title made in game, which its name doesn't tell. */

namespace CK3
{
class DynamicTemplate: commonItems::parser
{
  public:
	explicit DynamicTemplate(std::istream& theStream);

	[[nodiscard]] const auto& getDynamicTitleKey() const { return dynamicKey; }
	[[nodiscard]] const auto& getDynamicTitleRank() const { return dynamicRank; }

  private:
	void registerKeys();

	std::string dynamicKey;
	std::string dynamicRank;
};
} // namespace CK3

#endif // CK3_DYNAMIC_TEMPLATE_H
