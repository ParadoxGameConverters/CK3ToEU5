#ifndef CK3_CHARACTER_H
#define CK3_CHARACTER_H
#include "CharacterDomain.h"
#include "Date.h"
#include "Parser.h"
#include <map>
#include <optional>
#include <set>
#include <vector>

/* living={ 59337={ first_name="Shaozong_7ECD_5B97" birth=1135.1.1 female=yes culture=47 rite=34 dynasty_house=9597 skill={ 9 8 2 8 10 0 }
 *                   traits={ 51 48 59 } family_data={ primary_spouse=90677 child={ 90678 } } alive_data={ piety={ currency=600 } ... }
 *                   court_data={ employer=59743 council_task=11175 } landed_data={ domain={ 14661 } government=... } } }
 * dead_unprunable={ 67978={ ... dead_data={ date=1177.1.23 } } }
 *
 * first_name is a localization key (William, or Shaozong_7ECD_5B97 for "Shàozōng"). Traits are indices into the save's traits_lookup.
 * Since 1.20 characters follow a rite, not a faith; the rite knows its faith.
 *
 * nickname=nick_the_honest nickname_text="the Honest": the key, and the text as the save shows it. Newer saves have the text, and
 * it's all we have for nicknames built on the fly: nick_the_lord_of_realm is "the Lord of Banamba".
 */

namespace CK3
{
class Culture;
class Rite;
class House;
class Title;
class Character: commonItems::parser
{
  public:
	struct Skills
	{
		int diplomacy = 0;
		int martial = 0;
		int stewardship = 0;
		int intrigue = 0;
		int learning = 0;
		int prowess = 0;
	};

	using commonItems::parser::foundScalar;
	Character() = default;
	Character(std::istream& theStream, long long theID);

	[[nodiscard]] auto getID() const { return ID; }
	[[nodiscard]] const auto& getNameKey() const { return nameKey; }
	[[nodiscard]] const auto& getName() const { return name; } // localized (english) if we could, the key otherwise.
	[[nodiscard]] const auto& getNicknameKey() const { return nicknameKey; }
	[[nodiscard]] const auto& getNicknameText() const { return nicknameText; }
	[[nodiscard]] const auto& getNicknames() const { return nicknames; } // language -> text, if CK3's localization has a fixed one.
	[[nodiscard]] const auto& getBirthDate() const { return birthDate; }
	[[nodiscard]] const auto& getDeathDate() const { return deathDate; }
	[[nodiscard]] auto isDead() const { return dead; }
	[[nodiscard]] auto isFemale() const { return female; }
	[[nodiscard]] auto isKnight() const { return knight; }
	[[nodiscard]] auto isCouncilor() const { return councilor; }
	[[nodiscard]] const auto& getCultureID() const { return cultureID; }
	[[nodiscard]] const auto& getRiteID() const { return riteID; }
	[[nodiscard]] const auto& getHouseID() const { return houseID; }
	[[nodiscard]] const auto& getTraitIDs() const { return traitIDs; }
	[[nodiscard]] const auto& getSkills() const { return skills; }
	[[nodiscard]] auto getPiety() const { return piety; }
	[[nodiscard]] auto getPrestige() const { return prestige; }
	[[nodiscard]] auto getGold() const { return gold; }
	[[nodiscard]] const auto& getEmployerID() const { return employerID; }
	[[nodiscard]] const auto& getSpouseID() const { return spouseID; }
	[[nodiscard]] const auto& getChildrenIDs() const { return childrenIDs; }
	[[nodiscard]] const auto& getSuzerainID() const { return suzerainID; }
	[[nodiscard]] const auto& getDomain() const { return domain; }					  // only rulers have one.
	[[nodiscard]] const auto& getRegnalNameKey() const { return regnalNameKey; } // the name a pope or an emperor took on the throne.
	[[nodiscard]] const auto& getRegnalNames() const { return regnalNames; }	  // language -> text
	[[nodiscard]] bool hasTrait(const std::string& trait) const { return traits.contains(trait); }

	// linked data
	[[nodiscard]] const auto& getTraits() const { return traits; }
	[[nodiscard]] const auto& getCulture() const { return culture; }
	[[nodiscard]] const auto& getRite() const { return rite; }
	[[nodiscard]] const auto& getHouse() const { return house; }
	[[nodiscard]] const auto& getEmployer() const { return employer; }
	[[nodiscard]] const auto& getSpouse() const { return spouse; }
	[[nodiscard]] const auto& getSuzerain() const { return suzerain; }
	[[nodiscard]] const auto& getCourtierNames() const { return courtierNames; } // name -> is male
	[[nodiscard]] const auto& getCouncilors() const { return councilors; }
	[[nodiscard]] std::string getDynastyName() const; // english "de Villeneuve", or nothing.
	[[nodiscard]] std::string getGovernment() const;  // from the domain, or nothing.
	[[nodiscard]] std::shared_ptr<Title> getPrimaryTitle() const;

	void setName(const std::string& theName) { name = theName; }
	void setNicknames(const std::map<std::string, std::string>& theNicknames) { nicknames = theNicknames; }
	void setTraits(const std::set<std::string>& theTraits) { traits = theTraits; }
	void setCulture(const std::shared_ptr<Culture>& theCulture) { culture = theCulture; }
	void setRite(const std::shared_ptr<Rite>& theRite) { rite = theRite; }
	void setHouse(const std::shared_ptr<House>& theHouse) { house = theHouse; }
	void setEmployer(const std::shared_ptr<Character>& theEmployer) { employer = theEmployer; }
	void setSpouse(const std::shared_ptr<Character>& theSpouse) { spouse = theSpouse; }
	void setSuzerain(const std::shared_ptr<Character>& theSuzerain) { suzerain = theSuzerain; }
	void setCourtierNames(const std::map<std::string, bool>& theNames) { courtierNames = theNames; }
	void setCouncilors(const std::map<long long, std::shared_ptr<Character>>& theCouncilors) { councilors = theCouncilors; }
	void setRegnalNames(const std::map<std::string, std::string>& theNames) { regnalNames = theNames; }
	void resetCultureID() { cultureID.reset(); }
	void resetRiteID() { riteID.reset(); }
	void resetHouseID() { houseID.reset(); }
	void resetEmployerID() { employerID.reset(); }
	void resetSpouseID() { spouseID.reset(); }
	void resetSuzerainID() { suzerainID.reset(); }
	void dropTitleFromDomain(long long titleID) const;

  private:
	void registerKeys();
	[[nodiscard]] double parseCurrency(std::istream& theStream);

	parser deadParser;
	parser currencyParser;
	double currencyValue = 0;

	long long ID = 0;
	std::string nameKey;
	std::string name;
	std::string nicknameKey;
	std::string nicknameText;
	std::map<std::string, std::string> nicknames;
	date birthDate;
	std::optional<date> deathDate;
	bool dead = false;
	bool female = false;
	bool knight = false;
	bool councilor = false;
	std::optional<long long> cultureID;
	std::optional<long long> riteID;
	std::optional<long long> houseID;
	std::vector<int> traitIDs;
	std::string regnalNameKey;
	std::map<std::string, std::string> regnalNames;
	Skills skills;
	double piety = 0;
	double prestige = 0;
	double gold = 0;
	std::optional<long long> employerID;
	std::optional<long long> spouseID;
	std::vector<long long> childrenIDs;
	std::optional<long long> suzerainID;
	std::shared_ptr<CharacterDomain> domain;

	std::set<std::string> traits;
	std::shared_ptr<Culture> culture;
	std::shared_ptr<Rite> rite;
	std::shared_ptr<House> house;
	std::shared_ptr<Character> employer;
	std::shared_ptr<Character> spouse;
	std::shared_ptr<Character> suzerain;
	std::map<std::string, bool> courtierNames;
	std::map<long long, std::shared_ptr<Character>> councilors;
};
} // namespace CK3

#endif // CK3_CHARACTER_H
