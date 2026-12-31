#ifndef EU5_CHARACTER_MANAGER_H
#define EU5_CHARACTER_MANAGER_H
#include "CultureManager/EU5CultureManager.h"
#include "Date.h"
#include "DynastyMapper/DynastyMapper.h"
#include "EU5Character.h"
#include "EU5LocalizationLoader/EU5LocalizationLoader.h"
#include "NicknameMapper/NicknameMapper.h"
#include "RegionManager/RegionManager.h"
#include "RegnalNameMapper/RegnalNameMapper.h"
#include "TraitMapper/TraitMapper.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

/* The people who rule CK3's realms come along: the ruler, the consort and the heir of every converted country, with their houses
 * as dynasties. So does the ruler's family: their parents, dead or alive, and their living children. Everyone knows their father
 * and mother among those who came along, and parents come first in 05_characters.txt, as EU5 asks. Names are localization keys:
 * EU5's own where it has the name (name_birger), ours where it doesn't. Nicknames likewise: EU5's own, or EU5's under another key
 * (nickname_map.txt), or ours.
 *
 * Should the game start years after the save, everyone is as old at the start as they were in the save. A 40-year-old CK3 king
 * starting in 1444 would otherwise be 150.
 */

namespace CK3
{
class Character;
class CharacterManager;
class House;
class Title;
} // namespace CK3

namespace EU5
{
class Country;
class HeirSelection;
class HeirSelectionLoader;

class CharacterManager
{
  public:
	// The player's house keeps the coat the save has for it, even where it becomes one of EU5's dynasties: players draw their own.
	void loadMappers(const mappers::NicknameMapper& theNicknameMapper,
		 const mappers::DynastyMapper& theDynastyMapper,
		 const std::optional<long long>& thePlayerHouseID = std::nullopt)
	{
		nicknameMapper = theNicknameMapper;
		dynastyMapper = theDynastyMapper;
		playerHouseID = thePlayerHouseID;
	}

	void importRulers(const std::map<std::string, std::shared_ptr<Country>>& countries,
		 CultureManager& cultureManager,
		 const mappers::TraitMapper& traitMapper,
		 const RegionManager& regionManager,
		 const EU5LocalizationLoader& eu5Localizations,
		 const date& conversionDate,
		 const date& startDate);

	// After importRulers. The parents of rulers and their heirs, their living descendants, their brothers and sisters with theirs, and
	// everyone's spouses. Of the dead, only those the living descend from.
	void importFamilies(const std::map<std::string, std::shared_ptr<Country>>& countries,
		 const CK3::CharacterManager& ck3Characters,
		 CultureManager& cultureManager,
		 const mappers::TraitMapper& traitMapper,
		 const RegionManager& regionManager,
		 const EU5LocalizationLoader& eu5Localizations,
		 const date& conversionDate,
		 const date& startDate);

	// After importFamilies. An heir we name is a designated heir in EU5, and stays one whoever is born later: a daughter would keep her
	// place before a newborn son. So where EU5 comes to the same heir by itself, we leave it to EU5.
	void undesignateHeirs(const std::map<std::string, std::shared_ptr<Country>>& countries, const HeirSelectionLoader& heirSelectionLoader) const;

	// After importRulers. Who held the primary title before, each with a ruler_term, as vanilla has them; and the regnal numbers
	// of monarchs and theocrats, counted from them. Popes and emperors who took a name on the throne are counted by it.
	void importRulerHistory(const std::map<std::string, std::shared_ptr<Country>>& countries,
		 CultureManager& cultureManager,
		 const mappers::TraitMapper& traitMapper,
		 const mappers::RegnalNameMapper& regnalNameMapper,
		 const RegionManager& regionManager,
		 const EU5LocalizationLoader& eu5Localizations,
		 const date& conversionDate,
		 const date& startDate);

	[[nodiscard]] const auto& getCharacters() const { return characters; }
	[[nodiscard]] const auto& getDynasties() const { return dynasties; }
	[[nodiscard]] const auto& getLocalizations() const { return localizations; }

	// CK3 skills run to 20 or 30 for the great; EU5 abilities to 100. The main skill counts in full, the helping one half.
	[[nodiscard]] static int toAbility(int mainSkill, int helpingSkill);
	// Years to move CK3's dates by, so ages and reigns are as long as in the save: forward when EU5 starts after the save, back
	// when before it (a 1400 save started in 1337), not at all when the game starts on the save's date.
	[[nodiscard]] static int yearShift(const date& conversionDate, const date& startDate);
	[[nodiscard]] static date shiftDate(const date& theDate, int years);
	// Moved, but to no later than the day before the game starts: those born or dead between a year's start date and the save's
	// date would otherwise be born or die after it.
	[[nodiscard]] static date shiftBeforeStart(const date& theDate, int years, const date& startDate);
	// When the ruler took the throne, in EU5's time: the CK3 title's date, moved like birthdays, between birth and the start.
	[[nodiscard]] static date pickReignStart(const date& titleDate, const date& birthDate, int yearShift, const date& startDate);
	// How many ruler traits EU5 lets a ruler have this many years into their reign.
	[[nodiscard]] static int rulerTraitSlots(const date& reignStart, const date& now);
	// A key safe for a loc file: name_birger. EU5's own key, if EU5 knows the name.
	[[nodiscard]] static std::string sanitizeKey(const std::string& text);
	// Reign by reign (holder, first name key), the number each holder reigns under: the third Erik is Erik III. One who reigns
	// twice keeps their number.
	[[nodiscard]] static std::vector<int> pickRegnalNumbers(const std::vector<std::pair<long long, std::string>>& reigns);
	// EU5's government types with use_regnal_number = yes.
	[[nodiscard]] static bool usesRegnalNumbers(const std::string& governmentType);
	// The title's holders in order, ending with the current one. nullptr where it lay destroyed or its holder is lost to the save.
	[[nodiscard]] static std::vector<std::pair<date, std::shared_ptr<CK3::Character>>> getReigns(const CK3::Title& title);
	// The same characters, each after their father and mother.
	[[nodiscard]] static std::vector<std::shared_ptr<Character>> orderParentsFirst(const std::vector<std::shared_ptr<Character>>& characters);

  private:
	[[nodiscard]] std::shared_ptr<Character> getCharacter(const std::string& key) const;
	// The CK3 character ours was made from.
	[[nodiscard]] std::shared_ptr<CK3::Character> getSourceCharacter(const std::string& key, const CK3::CharacterManager& ck3Characters) const;
	// Tag -> the descendants and siblings of the country's ruler and heir. Someone who rules or inherits another country is left out
	// with all of theirs: they are that country's own family.
	[[nodiscard]] std::map<std::string, std::vector<std::shared_ptr<CK3::Character>>> collectBranches(
		 const std::map<std::string, std::shared_ptr<Country>>& countries,
		 const CK3::CharacterManager& ck3Characters,
		 const std::map<long long, std::vector<std::shared_ptr<CK3::Character>>>& parents) const;
	// Everyone alive, and the dead who have someone alive after them. Returns whether there is anyone alive. headIDs: rulers and heirs,
	// where we stop. visited: everyone we came to already, and whether their line lives.
	static bool collectDescendants(const CK3::Character& ancestor,
		 const CK3::CharacterManager& ck3Characters,
		 const std::set<long long>& headIDs,
		 std::map<long long, bool>& visited,
		 std::vector<std::shared_ptr<CK3::Character>>& descendants);
	// EU5 wants the marriage on both characters.
	static void marry(Character& character, Character& spouse);
	// Is the heir a child of the ruler, and first in line among the ruler's living children? When in doubt, no.
	[[nodiscard]] bool isNaturalHeir(const Character& heir, const Country& country, const HeirSelection& heirSelection) const;
	// Places the character's father and mother, then the character. visited: everyone we came to already.
	static void placeAfterParents(const std::shared_ptr<Character>& character,
		 const std::map<std::string, std::shared_ptr<Character>>& byKey,
		 std::set<std::string>& visited,
		 std::vector<std::shared_ptr<Character>>& ordered);
	std::string importCharacter(const CK3::Character& ck3Character,
		 const Country& country,
		 CultureManager& cultureManager,
		 const mappers::TraitMapper& traitMapper,
		 const RegionManager& regionManager,
		 const EU5LocalizationLoader& eu5Localizations,
		 int yearShift,
		 const date& startDate,
		 bool mayCreateCultures = true);
	std::string importDynasty(const CK3::House& house, const std::string& home);
	[[nodiscard]] std::optional<std::string> getEU5Dynasty(const CK3::House& house) const;
	std::string getFirstNameKey(const CK3::Character& ck3Character, const EU5LocalizationLoader& eu5Localizations);
	std::string getRegnalNameKey(const CK3::Character& ck3Character,
		 const mappers::RegnalNameMapper& regnalNameMapper,
		 const EU5LocalizationLoader& eu5Localizations);
	std::string getNicknameKey(const CK3::Character& ck3Character, const EU5LocalizationLoader& eu5Localizations);

	mappers::NicknameMapper nicknameMapper;
	mappers::DynastyMapper dynastyMapper;
	std::optional<long long> playerHouseID;

	std::vector<std::shared_ptr<Character>> characters;
	std::map<long long, std::string> importedCharacters; // CK3 id -> our key
	std::vector<Dynasty> dynasties;
	std::map<long long, std::string> importedHouses; // CK3 id -> our key
	std::map<std::string, std::map<std::string, std::string>> localizations;
};
} // namespace EU5

#endif // EU5_CHARACTER_MANAGER_H
