#ifndef EU5_VANILLA_BLOCK_H
#define EU5_VANILLA_BLOCK_H
#include "Parser.h"
#include <optional>
#include <vector>

/* A block from the vanilla setup that we pass through mostly as it is: a character, a dependency, an army. We keep its items
 * verbatim, in order, and can tell what a simple item says (tag = SWE, father = swe_birger_jarl) so that we know whether to keep
 * it at all, or which of its items to drop.
 */

namespace EU5
{
class VanillaBlock: commonItems::parser
{
  public:
	using commonItems::parser::foundScalar; // Was it a lone value (key = none) where the block should be?
	using commonItems::parser::getScalar;
	VanillaBlock() = default;
	explicit VanillaBlock(std::istream& theStream);

	[[nodiscard]] const auto& getItems() const { return items; }							// key -> "= value" or "= { ... }", in file order, duplicates and all.
	[[nodiscard]] std::optional<std::string> getValue(const std::string& key) const; // First simple value of that key, unquoted.
	[[nodiscard]] std::vector<std::string> getValues(const std::string& key) const;	// All simple values of that key.
	[[nodiscard]] bool hasItem(const std::string& key) const;

	void removeItemsWithValue(const std::string& key, const std::string& value);

	// "key = { ... }", whole, for writing back out. Tab-indented by the caller.
	[[nodiscard]] std::string toString(const std::string& key) const;

  private:
	void registerKeys();

	std::vector<std::pair<std::string, std::string>> items;
};
} // namespace EU5

#endif // EU5_VANILLA_BLOCK_H
