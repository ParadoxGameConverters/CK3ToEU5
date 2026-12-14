#ifndef EU5_VANILLA_BLOCK_H
#define EU5_VANILLA_BLOCK_H
#include "Parser.h"
#include <functional>
#include <optional>
#include <set>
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
	// item is what the item holds, if it is a block; empty for a simple value.
	void removeItemsIf(const std::function<bool(const std::string& key, const VanillaBlock& item)>& predicate);
	void setValue(const std::string& key, const std::string& value); // The first item of that key, or a new one at the end.

	// Every simple value of these keys, however deep: ruler = X as well as ruler_term = { character = Y }.
	[[nodiscard]] std::vector<std::string> findValuesDeep(const std::set<std::string>& keys) const { return findValuesDeep(items, keys); }
	[[nodiscard]] static std::vector<std::string> findValuesDeep(const std::vector<std::pair<std::string, std::string>>& theItems,
		 const std::set<std::string>& keys);

	// "key = { ... }", whole, for writing back out. Tab-indented by the caller.
	[[nodiscard]] std::string toString(const std::string& key) const;

  private:
	void registerKeys();
	// raw is "= value", "= "value"" or "= { ... }". Only the first two are simple.
	[[nodiscard]] static std::optional<std::string> getSimpleValue(const std::string& raw);

	std::vector<std::pair<std::string, std::string>> items;
};
} // namespace EU5

#endif // EU5_VANILLA_BLOCK_H
