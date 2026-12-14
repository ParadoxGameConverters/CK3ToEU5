#ifndef CK3_TRAIT_H
#define CK3_TRAIT_H
#include "Parser.h"
#include <optional>

/* A trait from common/traits. We only want the index a few of them spell out (index = 91); the rest are numbered in file order. */

namespace CK3
{
class Trait: commonItems::parser
{
  public:
	explicit Trait(std::istream& theStream);

	[[nodiscard]] const auto& getIndex() const { return index; }

  private:
	void registerKeys();

	std::optional<int> index;
};
} // namespace CK3

#endif // CK3_TRAIT_H
