#ifndef EU5_COUNTRY_MANAGER_H
#define EU5_COUNTRY_MANAGER_H
#include "CountryRankMapper/CountryRankMapper.h"
#include "CountryTemplateMapper/CountryTemplateMapper.h"
#include "CultureManager/EU5CultureManager.h"
#include "DefaultMapParser/DefaultMapParser.h"
#include "EU5Country.h"
#include "GovernmentMapper/GovernmentMapper.h"
#include "GovernmentTypeLoader/GovernmentTypeLoader.h"
#include "HeirSelectionLoader/HeirSelectionLoader.h"
#include "LocationManager/LocationManager.h"
#include "ProvinceMapper/ProvinceMapper.h"
#include "RegionManager/RegionManager.h"
#include "SetupTemplateLoader/SetupTemplateLoader.h"
#include "SuccessionMapper/SuccessionMapper.h"
#include "TitleTagMapper/TitleTagMapper.h"
#include "VanillaSetupLoader/VanillaCountry.h"
#include <map>
#include <memory>
#include <set>
#include <string>

/* Every independent CK3 realm with land becomes an EU5 country. First we hand out tags, asking the tag mappings with the realm's
 * capital, so that k_france sitting in Paris is FRA. Once the locations are shared out we know what each realm really got, and
 * fill in the rest: capital, rank, government and heir selection, culture and religion from the ruler, colors and names.
 *
 * A realm that ends up with no location at all (its whole land mapped onto someone else's) is no country.
 */

namespace CK3
{
class House;
class Title;
} // namespace CK3

namespace EU5
{
using Localizations = std::map<std::string, std::map<std::string, std::string>>; // key -> language -> text

class CountryManager
{
  public:
	void importCK3Realms(const std::map<std::string, std::shared_ptr<CK3::Title>>& independentTitles,
		 mappers::TitleTagMapper& titleTagMapper,
		 const mappers::ProvinceMapper& provinceMapper);
	void dropLandless();
	// After convertCountries: the vanilla setup template each country includes, for the laws, privileges, parliament and societal
	// values vanilla countries get from theirs. religionGroups: EU5 religion -> its group, ours included.
	void applyTemplates(const mappers::CountryTemplateMapper& templateMapper,
		 const std::map<std::string, std::string>& religionGroups,
		 const RegionManager& regionManager,
		 const DefaultMapParser& defaultMapParser);
	// After applyTemplates: what CK3 knows better than the template. How centralized the realm is, from its crown or tribal authority,
	// around the template's value. The marriage law its faith's doctrines ask for, where EU5 allows it. And an heir religion law that fits
	// the heir selection we gave it: an elected theocrat has no heir of the ruler's religion, anyone else has nothing but.
	void applyLaws(const SetupTemplateLoader& setupTemplateLoader,
		 const HeirSelectionLoader& heirSelectionLoader,
		 const std::map<std::string, std::string>& religionGroups);
	// After convertCountries: a country of a faith with schools - Sunni, Shia, Hindu - follows one, as vanilla's do. Before CK3
	// cuts into vanilla's countries. religions: tag -> the faith vanilla's country definitions give it.
	void assignReligiousSchools(const std::map<std::string, VanillaCountry>& vanillaCountries, const std::map<std::string, std::string>& religions);
	// After convertCountries: a Muslim realm CK3 named after its dynasty goes by its title's own name. EU5 puts the ruler's dynasty before a
	// Muslim country's name (country_name_construction_sultanate), and Almoravid Sultanate of Almoravid says it twice. Elsewhere the
	// dynasty is the name. religionGroups: EU5 religion -> its group, ours included.
	void undoubleDynasticNames(const std::map<std::string, std::string>& religionGroups);
	void convertCountries(const LocationManager& locationManager,
		 const mappers::CountryRankMapper& countryRankMapper,
		 const mappers::GovernmentMapper& governmentMapper,
		 const mappers::SuccessionMapper& successionMapper,
		 const GovernmentTypeLoader& governmentTypeLoader,
		 CultureManager& cultureManager,
		 const RegionManager& regionManager);

	[[nodiscard]] const auto& getCountries() const { return countries; }
	[[nodiscard]] std::set<std::string> getTags() const;
	[[nodiscard]] std::set<std::string> getCapitals() const;
	[[nodiscard]] Localizations getLocalizations() const;

	// The capital we had in mind, if the realm still owns it; otherwise its best guess among what it does own.
	[[nodiscard]] static std::string pickCapital(const std::string& wantedCapital, const std::set<std::string>& ownedLocations);
	// We need both the succession and the gender law to tell salic from cognatic. A title has laws of its own only where they differ from
	// its ruler's, as elective kingdoms do. The rest go by the ruler's realm laws.
	[[nodiscard]] static std::optional<std::string> pickHeirSelection(const std::set<std::string>& titleLaws,
		 const std::set<std::string>& realmLaws,
		 const mappers::SuccessionMapper& successionMapper);
	[[nodiscard]] static std::string getTier(const CK3::Title& title);
	// CK3's gold, scaled to EU5's: vanilla sets a treasury only for the notably rich or indebted (Venice 500, Mali 2500, Denmark -500)
	// and leaves the rest to EU5. So do we.
	[[nodiscard]] static std::optional<int> pickStartingGold(double ck3Gold);
	// language -> name, and language -> adjective, for a country of this title and religion group. See undoubleDynasticNames.
	[[nodiscard]] static std::pair<std::map<std::string, std::string>, std::map<std::string, std::string>> pickNames(const CK3::Title& title,
		 const std::string& religionGroup);
	// Crown authority (or tribal authority) moves the template's value: limited authority is what the templates already describe,
	// each step up is 20 points more centralized, each down 20 more decentralized. No authority law, no opinion.
	[[nodiscard]] static std::optional<int> pickCentralization(const std::set<std::string>& ck3Laws, const std::optional<int>& templateCentralization);
	// doctrine_monogamy wants monogamous marriage, doctrine_polygamy and doctrine_concubines want more wives, where EU5 lets the faith
	// have them (muslim_marriage for Muslims, polygyny for pagans and Hindus). nullopt where the template's law already fits.
	[[nodiscard]] static std::optional<std::string> pickMarriageLaw(const std::vector<std::string>& ck3Doctrines,
		 const std::string& governmentType,
		 const std::string& religion,
		 const std::string& religionGroup,
		 const std::optional<std::string>& templateLaw);
	// nullopt where the template's law already fits the heir selection.
	[[nodiscard]] static std::optional<std::string> pickHeirReligionLaw(const std::string& heirSelection,
		 const HeirSelectionLoader& heirSelectionLoader,
		 const std::optional<std::string>& templateLaw);
	// The school of vanilla's holder of the capital, if it shares the faith; otherwise the school most of the faith's land follows.
	// vanillaSchools: location -> the faith and school of vanilla's country holding it.
	[[nodiscard]] static std::optional<std::string> pickReligiousSchool(const std::string& religion,
		 const std::string& capital,
		 const std::map<std::string, std::pair<std::string, std::string>>& vanillaSchools);
	// What the template map looks at: government, religion and its group, everything above the capital, and whether any of its land
	// has a port.
	[[nodiscard]] static mappers::CountryProfile getTemplateProfile(const Country& country,
		 const std::map<std::string, std::string>& religionGroups,
		 const RegionManager& regionManager,
		 const DefaultMapParser& defaultMapParser);

  private:
	[[nodiscard]] static std::string getGenderLaw(const std::set<std::string>& laws); // or nothing, if there is none.
	[[nodiscard]] static std::optional<std::string> getCapitalLocation(const CK3::Title& title, const mappers::ProvinceMapper& provinceMapper);
	// Government type, reforms, laws and heir selection, from the title's government and succession law.
	// The heir selection has to be one EU5 lets that government type have.
	static void convertGovernment(const std::string& tag,
		 const CK3::Title& title,
		 CountryDetails& details,
		 const mappers::GovernmentMapper& governmentMapper,
		 const mappers::SuccessionMapper& successionMapper,
		 const GovernmentTypeLoader& governmentTypeLoader);
	// The ruler's faith and culture are the country's. Failing that, those of most people in its capital.
	static void convertCultureAndReligion(const std::string& tag,
		 const CK3::Title& title,
		 CountryDetails& details,
		 const LocationManager& locationManager,
		 CultureManager& cultureManager,
		 const RegionManager& regionManager);

	std::map<std::string, std::shared_ptr<Country>> countries;
	std::map<std::string, std::string> wantedCapitals; // tag -> location
};
} // namespace EU5

#endif // EU5_COUNTRY_MANAGER_H
