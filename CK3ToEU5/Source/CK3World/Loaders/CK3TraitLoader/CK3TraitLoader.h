#ifndef CK3_TRAIT_LOADER_H
#define CK3_TRAIT_LOADER_H
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <map>
#include <optional>

/* Characters in the save list their traits as numbers (traits = { 75 48 62 1 }). Since CK3 1.21 (or thereabouts) the save itself
 * carries the key to those numbers, traits_lookup = { education_intrigue_1 education_intrigue_2 ... }, counted from 0, and that
 * is what we use. This loader is the fallback for a save without one: it reads common/traits in file order and numbers the traits
 * the same way, from 0, unless a trait spells out its own index.
 */

namespace CK3
{
class TraitLoader: commonItems::parser
{
  public:
	TraitLoader() = default;

	void loadTraits(const commonItems::ModFilesystem& modFS);
	void loadTraits(std::istream& theStream);

	[[nodiscard]] const auto& getTraits() const { return traits; }
	[[nodiscard]] std::optional<std::string> getTraitForID(int theID) const;

  private:
	void registerKeys();

	int index = 0;
	std::map<int, std::string> traits;
};
} // namespace CK3

#endif // CK3_TRAIT_LOADER_H
