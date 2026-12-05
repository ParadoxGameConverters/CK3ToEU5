#ifndef CK3_COUNTY_DETAIL_H
#define CK3_COUNTY_DETAIL_H
#include "Parser.h"
#include <optional>

/* county_manager={ counties={ c_middlesex={ prosperity=37 county_control=100 culture=241 rite=0 } } }
 *
 * What a county's people are like: their culture and rite, and how well off they are. Prosperity replaced development in CK3 1.20,
 * on the same 0-100 scale. Note that rite 0 is a perfectly valid rite (usually catholic), and 4294967295 means none.
 */

namespace CK3
{
class Culture;
class Rite;
class CountyDetail: commonItems::parser
{
  public:
	using commonItems::parser::foundScalar;
	CountyDetail() = default;
	CountyDetail(std::istream& theStream, std::string theName);

	[[nodiscard]] const auto& getName() const { return name; }
	[[nodiscard]] auto getProsperity() const { return prosperity; }
	[[nodiscard]] auto getCountyControl() const { return countyControl; }
	[[nodiscard]] const auto& getCultureID() const { return cultureID; }
	[[nodiscard]] const auto& getRiteID() const { return riteID; }
	[[nodiscard]] auto isDeJureHRE() const { return deJureHRE; }

	// linked data
	[[nodiscard]] const auto& getCulture() const { return culture; }
	[[nodiscard]] const auto& getRite() const { return rite; }

	void setCulture(const std::shared_ptr<Culture>& theCulture) { culture = theCulture; }
	void setRite(const std::shared_ptr<Rite>& theRite) { rite = theRite; }
	void resetCultureID() { cultureID.reset(); }
	void resetRiteID() { riteID.reset(); }
	void setDeJureHRE() { deJureHRE = true; }

  private:
	void registerKeys();

	std::string name;
	int prosperity = 0;
	double countyControl = 0;
	std::optional<long long> cultureID;
	std::optional<long long> riteID;
	bool deJureHRE = false;

	std::shared_ptr<Culture> culture;
	std::shared_ptr<Rite> rite;
};
} // namespace CK3

#endif // CK3_COUNTY_DETAIL_H
