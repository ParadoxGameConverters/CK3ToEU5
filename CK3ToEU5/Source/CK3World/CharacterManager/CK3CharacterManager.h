#ifndef CK3_CHARACTER_MANAGER_H
#define CK3_CHARACTER_MANAGER_H
#include "CK3Character.h"
#include "Parser.h"
#include <map>

/* Both living={} and dead_unprunable={} go in here. The dead are needed because titles, houses and confederations point at them.
 * Linking sideloads a culture and rite from the house head for anyone missing their own (CK3ToEU4 did the same).
 */

namespace CK3
{
class CultureManager;
class ReligionManager;
class DynastyManager;
class TitleManager;
class TraitLoader;
class LocalizationLoader;
class CharacterManager: commonItems::parser
{
  public:
	CharacterManager() = default;

	void loadCharacters(std::istream& theStream);

	void linkCultures(const CultureManager& cultureManager) const;
	void linkRites(const ReligionManager& religionManager) const;
	void linkHouses(const DynastyManager& dynastyManager) const;
	void linkTitles(const TitleManager& titleManager) const;
	void linkCharacters() const;
	void linkTraits(const std::vector<std::string>& traitsLookup, const TraitLoader& traitLoader) const;
	void localizeNames(const LocalizationLoader& localizationLoader) const;
	void localizeRegnalNames(const LocalizationLoader& localizationLoader) const;

	[[nodiscard]] const auto& getCharacters() const { return characters; }
	[[nodiscard]] std::shared_ptr<Character> getCharacter(long long theID) const;

  private:
	void registerKeys();

	std::map<long long, std::shared_ptr<Character>> characters;
};
} // namespace CK3

#endif // CK3_CHARACTER_MANAGER_H
