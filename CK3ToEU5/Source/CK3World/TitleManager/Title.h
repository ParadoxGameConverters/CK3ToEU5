#ifndef CK3_TITLE_H
#define CK3_TITLE_H
#include "Color.h"
#include "Date.h"
#include "Parser.h"
#include <map>
#include <optional>
#include <set>
#include <vector>

/* landed_titles={ landed_titles={ 202={ type=title_type_default_static key=e_hre de_jure_vassals={ 3643 959 } holder=56663 date=1152.2.15
 *                                       heir={ 66088 } claim={ 53762 } history={ 800.12.25=10313 814.1.28={ type=destroyed holder=10313 } }
 *                                       capital=869 laws={ ... } succession_election={ electors={ 56663 58045 } } coat_of_arms_id=3
 *                                       title_name_data={ name="Holy Roman Empire" adj="Imperial" title_history_names={ ... } } } } }
 *
 * A title as the save knows it. We keep the save's IDs, and the crosslinking puts the actual lieges, vassals, holders and so on next to them.
 * The static side of a title (de jure liege, color, barony province) comes from CK3's own files - the "clay", our LandedTitle.
 *
 * Levels: b_ c_ d_ k_ e_ h_ are obvious. Dynamic ones (x_d_mc_0, d_laamp_3, x_c_nomad_1) have a tier in dynamic_templates, and
 * whatever slips through is guessed from vassals and lieges.
 */

namespace CK3
{
class Character;
class CoatOfArms;
class CountyDetail;
class LandedTitle;
class Province;

enum class LEVEL
{
	BARONY = 0,
	COUNTY = 1,
	DUCHY = 2,
	KINGDOM = 3,
	EMPIRE = 4,
	HEGEMONY = 5
};

// Virtual county-level titles with no land of their own: noble families (c_nf_) and merchant families (c_merchant_).
inline bool isVirtualCounty(const std::string& titleName)
{
	return titleName.starts_with("c_nf_") || titleName.starts_with("c_merchant_");
}

// Cardinal titles (d_cd_) are landless duchies held next to the cardinal's actual land.
inline bool isCardinalTitle(const std::string& titleName)
{
	return titleName.starts_with("d_cd_");
}

class Title: commonItems::parser
{
  public:
	using commonItems::parser::foundScalar;
	Title() = default;
	Title(std::istream& theStream, long long theID, const commonItems::Color::Factory& colorFactory);

	// raw save data
	[[nodiscard]] auto getID() const { return ID; }
	[[nodiscard]] const auto& getName() const { return name; }					 // e_hre. Never changes.
	[[nodiscard]] const auto& getType() const { return type; }					 // title_type_default_static, title_type_mercenary_company...
	[[nodiscard]] const auto& getDisplayName() const { return displayName; } // what the save called it, in the save's language.
	// What CK3 shows for a clan's realm: Iljigin-Perm Mongols. Empty when the title has none.
	[[nodiscard]] const auto& getSpecificName() const { return specificName; }
	[[nodiscard]] const auto& getAdjective() const { return adjective; }
	[[nodiscard]] const auto& getArticle() const { return article; }
	[[nodiscard]] std::optional<std::string> getAlteredName() const; // the latest name from title history, if it differs from the key.
	[[nodiscard]] const auto& getCreationDate() const { return creationDate; }
	[[nodiscard]] const auto& getHistoryGovernment() const { return historyGovernment; }
	[[nodiscard]] const auto& getLaws() const { return laws; }
	[[nodiscard]] const auto& getCapitalID() const { return capitalID; }
	[[nodiscard]] const auto& getDFLiegeID() const { return dfLiegeID; }
	[[nodiscard]] const auto& getDJLiegeID() const { return djLiegeID; }
	[[nodiscard]] const auto& getDJVassalIDs() const { return djVassalIDs; }
	[[nodiscard]] const auto& getHolderID() const { return holderID; }
	[[nodiscard]] const auto& getHeirIDs() const { return heirIDs; }
	[[nodiscard]] const auto& getClaimantIDs() const { return claimantIDs; }
	[[nodiscard]] const auto& getElectorIDs() const { return electorIDs; }
	[[nodiscard]] const auto& getHolderHistoryIDs() const { return holderHistoryIDs; } // date -> holder, or nothing when the title was destroyed.
	[[nodiscard]] const auto& getCoatID() const { return coatID; }
	[[nodiscard]] const auto& getConfederationID() const { return confederationID; }
	[[nodiscard]] auto isTheocraticLease() const { return theocraticLease; }
	[[nodiscard]] auto isCountyCapitalBarony() const { return countyCapitalBarony; }
	[[nodiscard]] auto isDuchyCapitalBarony() const { return duchyCapitalBarony; }

	// derived
	[[nodiscard]] LEVEL getLevel() const;
	[[nodiscard]] bool isLandless() const;
	[[nodiscard]] bool isRenamed() const { return getAlteredName().has_value(); }
	[[nodiscard]] std::optional<commonItems::Color> getColor() const;
	[[nodiscard]] std::string getHolderGovernment() const;
	[[nodiscard]] std::set<int> getProvinceIDs() const;											// a barony's province, or all baronies' provinces under a county.
	[[nodiscard]] std::string getLocalizedName(const std::string& language) const;		// falls back to english, then the save, then the key.
	[[nodiscard]] std::string getLocalizedAdjective(const std::string& language) const; // falls back to english, then the save.

	// linked data
	[[nodiscard]] const auto& getCapital() const { return capital; } // a county, even for kingdoms.
	[[nodiscard]] const auto& getDFLiege() const { return dfLiege; }
	[[nodiscard]] const auto& getDJLiege() const { return djLiege; }
	[[nodiscard]] const auto& getDFVassals() const { return dfVassals; }
	[[nodiscard]] const auto& getDJVassals() const { return djVassals; }
	[[nodiscard]] const auto& getHolder() const { return holder; }
	[[nodiscard]] const auto& getHeirs() const { return heirs; }
	[[nodiscard]] const auto& getClaimants() const { return claimants; }
	[[nodiscard]] const auto& getElectors() const { return electors; }
	[[nodiscard]] const auto& getHolderHistory() const { return holderHistory; } // nullptr when destroyed, or the holder is gone from the save.
	[[nodiscard]] const auto& getCoat() const { return coat; }
	[[nodiscard]] const auto& getLandedTitle() const { return landedTitle; }	// the clay.
	[[nodiscard]] const auto& getProvince() const { return province; }			// baronies only.
	[[nodiscard]] const auto& getCountyDetail() const { return countyDetail; } // counties only.
	[[nodiscard]] const auto& getOwnedDFCounties() const { return ownedDFCounties; }
	[[nodiscard]] const auto& getOwnedDJCounties() const { return ownedDJCounties; }
	[[nodiscard]] const auto& getGeneratedLiege() const { return generatedLiege; }
	[[nodiscard]] const auto& getGeneratedVassals() const { return generatedVassals; }
	[[nodiscard]] const auto& getHoldingTitle() const { return holdingTitle; } // counties only: the independent title they end up in.
	[[nodiscard]] const auto& getLocalizedNames() const { return localizedNames; }
	[[nodiscard]] const auto& getLocalizedAdjectives() const { return localizedAdjectives; }
	// A title named after its dynasty: what it is called otherwise. Empty for all the rest.
	[[nodiscard]] const auto& getLocalizedOwnNames() const { return localizedOwnNames; }
	[[nodiscard]] const auto& getLocalizedOwnAdjectives() const { return localizedOwnAdjectives; }
	// A title going by a cultural name: the English name it has otherwise, Orkney for Orkneyjar. EU5 tags are matched by it.
	[[nodiscard]] const auto& getCanonicalName() const { return canonicalName; }
	[[nodiscard]] auto isHREEmperor() const { return HREEmperor; }
	[[nodiscard]] auto isInHRE() const { return inHRE; }
	[[nodiscard]] auto isThePope() const { return thePope; }
	[[nodiscard]] auto isElectorate() const { return electorate; }
	[[nodiscard]] auto isCustomTitle() const { return customTitle; }

	// linkage
	void setCapital(const std::shared_ptr<Title>& theCapital) { capital = theCapital; }
	void setDFLiege(const std::shared_ptr<Title>& theLiege);
	void setDJLiege(const std::shared_ptr<Title>& theLiege);
	void setDFVassals(const std::map<long long, std::shared_ptr<Title>>& theVassals) { dfVassals = theVassals; }
	void addDFVassal(const std::shared_ptr<Title>& theVassal);
	void setDJVassals(const std::map<long long, std::shared_ptr<Title>>& theVassals) { djVassals = theVassals; }
	void setHolder(const std::shared_ptr<Character>& theHolder);
	void setHeirs(const std::vector<std::shared_ptr<Character>>& theHeirs) { heirs = theHeirs; }
	void setClaimants(const std::map<long long, std::shared_ptr<Character>>& theClaimants) { claimants = theClaimants; }
	void setElectors(const std::map<long long, std::shared_ptr<Character>>& theElectors) { electors = theElectors; }
	void setHolderHistory(const std::vector<std::pair<date, std::shared_ptr<Character>>>& theHistory) { holderHistory = theHistory; }
	void setCoat(const std::shared_ptr<CoatOfArms>& theCoat) { coat = theCoat; }
	void setLandedTitle(const std::shared_ptr<LandedTitle>& theClay) { landedTitle = theClay; }
	void setProvince(const std::shared_ptr<Province>& theProvince) { province = theProvince; }
	void setCountyDetail(const std::shared_ptr<CountyDetail>& theDetail) { countyDetail = theDetail; }
	void setLocalizedNames(const std::map<std::string, std::string>& theNames) { localizedNames = theNames; }
	void setLocalizedAdjectives(const std::map<std::string, std::string>& theAdjectives) { localizedAdjectives = theAdjectives; }
	void setLocalizedOwnNames(const std::map<std::string, std::string>& theNames) { localizedOwnNames = theNames; }
	void setLocalizedOwnAdjectives(const std::map<std::string, std::string>& theAdjectives) { localizedOwnAdjectives = theAdjectives; }
	void setCanonicalName(const std::string& theName) { canonicalName = theName; }
	void resetDFLiege();
	void resetDJLiege();
	void resetHolder();
	void resetCapital() { capitalID.reset(); }

	// processing
	void setDynamicLevel(const LEVEL theLevel) { dynamicLevel = theLevel; }
	void setCustomTitle() { customTitle = true; }
	void setHREEmperor() { HREEmperor = true; }
	void setInHRE() { inHRE = true; }
	void setThePope() { thePope = true; }
	void setElectorate() { electorate = true; }
	void setGeneratedLiege(const std::shared_ptr<Title>& theLiege) { generatedLiege = theLiege; }
	void addGeneratedVassal(const std::shared_ptr<Title>& theVassal);
	void setHoldingTitle(const std::shared_ptr<Title>& theTitle) { holdingTitle = theTitle; }
	void setOwnedDFCounties(const std::map<std::string, std::shared_ptr<Title>>& theCounties) { ownedDFCounties = theCounties; }
	void setOwnedDJCounties(const std::map<std::string, std::shared_ptr<Title>>& theCounties) { ownedDJCounties = theCounties; }
	void dropTitleFromDFVassals(long long titleID);
	void grantIndependence();
	void brickTitle();
	void relinkDeFactoVassals();
	void congregateDFCounties();
	void congregateDJCounties();
	[[nodiscard]] int flagDeJureHREProvinces() const;
	[[nodiscard]] std::map<std::string, std::shared_ptr<Title>> coalesceDFCounties() const;
	[[nodiscard]] std::map<std::string, std::shared_ptr<Title>> coalesceDJCounties() const;
	[[nodiscard]] bool areDFLiegeAndDJLiegeSet() const { return dfLiege && djLiege; }
	[[nodiscard]] bool areDFLiegeAndDJLiegeSame() const { return areDFLiegeAndDJLiegeSet() && dfLiege->getID() == djLiege->getID(); }

	static std::string cleanUpDisplayName(const std::string& theName);

  private:
	void registerKeys(const commonItems::Color::Factory& colorFactory);
	void registerNameKeys();
	void parseHistoryEntry(const date& theDate, std::istream& theStream);
	[[nodiscard]] LEVEL getLevel(int depth) const;

	parser nameParser;
	parser electionParser;
	parser historyParser;

	long long ID = 0;
	std::string name;
	std::string type;
	std::string displayName;
	std::string adjective;
	std::string article;
	std::string alteredName;
	std::string specificName;
	date creationDate;
	std::string historyGovernment;
	std::set<std::string> laws;
	std::optional<long long> capitalID;
	std::optional<long long> dfLiegeID;
	std::optional<long long> djLiegeID;
	std::vector<long long> djVassalIDs;
	std::optional<long long> holderID;
	std::vector<long long> heirIDs;
	std::vector<long long> claimantIDs;
	std::vector<long long> electorIDs;
	std::vector<std::pair<date, std::optional<long long>>> holderHistoryIDs;
	std::optional<long long> coatID;
	std::optional<long long> confederationID;
	std::optional<commonItems::Color> color;
	bool landless = false;
	bool theocraticLease = false;
	bool countyCapitalBarony = false;
	bool duchyCapitalBarony = false;
	std::optional<LEVEL> dynamicLevel;

	std::shared_ptr<Title> capital;
	std::shared_ptr<Title> dfLiege;
	std::shared_ptr<Title> djLiege;
	std::map<long long, std::shared_ptr<Title>> dfVassals;
	std::map<long long, std::shared_ptr<Title>> djVassals;
	std::shared_ptr<Character> holder;
	std::vector<std::shared_ptr<Character>> heirs;
	std::map<long long, std::shared_ptr<Character>> claimants;
	std::map<long long, std::shared_ptr<Character>> electors;
	std::vector<std::pair<date, std::shared_ptr<Character>>> holderHistory;
	std::shared_ptr<CoatOfArms> coat;
	std::shared_ptr<LandedTitle> landedTitle;
	std::shared_ptr<Province> province;
	std::shared_ptr<CountyDetail> countyDetail;
	std::map<std::string, std::string> localizedNames;
	std::map<std::string, std::string> localizedAdjectives;
	std::map<std::string, std::string> localizedOwnNames;
	std::map<std::string, std::string> localizedOwnAdjectives;
	std::optional<std::string> canonicalName;

	std::map<std::string, std::shared_ptr<Title>> ownedDFCounties; // every county owns itself; independents own everything under them.
	std::map<std::string, std::shared_ptr<Title>> ownedDJCounties;
	std::shared_ptr<Title> generatedLiege;									 // the liege we split this vassal off from.
	std::map<std::string, std::shared_ptr<Title>> generatedVassals; // the vassals we split off.
	std::shared_ptr<Title> holdingTitle;
	bool HREEmperor = false;
	bool inHRE = false;
	bool thePope = false;
	bool electorate = false;
	bool customTitle = false;
};
} // namespace CK3

#endif // CK3_TITLE_H
