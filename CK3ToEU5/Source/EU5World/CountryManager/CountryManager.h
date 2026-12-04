#ifndef EU5_COUNTRY_MANAGER_H
#define EU5_COUNTRY_MANAGER_H
#include "CountryRankMapper/CountryRankMapper.h"
#include "CultureMapper/CultureMapper.h"
#include "EU5Country.h"
#include "GovernmentMapper/GovernmentMapper.h"
#include "LocationManager/LocationManager.h"
#include "ProvinceMapper/ProvinceMapper.h"
#include "RegionManager/RegionManager.h"
#include "ReligionMapper/ReligionMapper.h"
#include "SuccessionMapper/SuccessionMapper.h"
#include "TitleTagMapper/TitleTagMapper.h"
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
class Title;
}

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
	void convertCountries(const LocationManager& locationManager,
		 const mappers::CountryRankMapper& countryRankMapper,
		 const mappers::GovernmentMapper& governmentMapper,
		 const mappers::SuccessionMapper& successionMapper,
		 const mappers::CultureMapper& cultureMapper,
		 const mappers::ReligionMapper& religionMapper,
		 const RegionManager& regionManager);

	[[nodiscard]] const auto& getCountries() const { return countries; }
	[[nodiscard]] std::set<std::string> getTags() const;
	[[nodiscard]] std::set<std::string> getCapitals() const;
	[[nodiscard]] Localizations getLocalizations() const;

	// The capital we had in mind, if the realm still owns it; otherwise its best guess among what it does own.
	[[nodiscard]] static std::string pickCapital(const std::string& wantedCapital, const std::set<std::string>& ownedLocations);
	// CK3 keeps the gender law next to the succession law. We need both to tell salic from cognatic.
	[[nodiscard]] static std::optional<std::string> pickHeirSelection(const std::set<std::string>& laws, const mappers::SuccessionMapper& successionMapper);
	[[nodiscard]] static std::string getTier(const CK3::Title& title);

  private:
	[[nodiscard]] static std::optional<std::string> getCapitalLocation(const CK3::Title& title, const mappers::ProvinceMapper& provinceMapper);

	std::map<std::string, std::shared_ptr<Country>> countries;
	std::map<std::string, std::string> wantedCapitals; // tag -> location
};
} // namespace EU5

#endif // EU5_COUNTRY_MANAGER_H
