#ifndef CK3_LANDED_TITLE_H
#define CK3_LANDED_TITLE_H
#include "Color.h"
#include "Parser.h"
#include <map>
#include <optional>
#include <string>
#include <vector>

/* A title as common/landed_titles defines it: the de jure clay. Titles are nested by rank, so h_ holds e_, e_ holds k_ and so on
 * down to the baronies, which point at actual map provinces (b_london = { province = 1520 }). We read them recursively and keep
 * both directions of the nesting, the parent as deJureLiege and the children as deJureVassals, by name.
 *
 * The save has its own, living version of all of this (TitleManager), but only the files know which provinces make up a barony,
 * what color a county paints the map with, which county is the capital of a kingdom, and what each culture calls a title
 * (cultural_names). Dynamic, custom and family titles exist only in the save and will not be found here.
 */

namespace CK3
{
class LandedTitle: commonItems::parser
{
  public:
	using commonItems::parser::foundScalar;
	LandedTitle() = default;
	LandedTitle(std::istream& theStream, std::string theName, const commonItems::Color::Factory& colorFactory);

	[[nodiscard]] const auto& getName() const { return name; }
	[[nodiscard]] const auto& getColor() const { return color; }
	[[nodiscard]] const auto& getCapital() const { return capital; }		  // a county, if anything.
	[[nodiscard]] const auto& getProvinceID() const { return provinceID; } // only baronies have these.
	[[nodiscard]] const auto& getDeJureLiege() const { return deJureLiege; }
	[[nodiscard]] const auto& getDeJureVassals() const { return deJureVassals; } // names, in file order.
	[[nodiscard]] const auto& getNestedTitles() const { return nestedTitles; }	  // the vassals themselves, for the loader to collect.
	[[nodiscard]] const auto& getCulturalNames() const { return culturalNames; } // name list ("norse", no name_list_ prefix) -> key, cn_gardariki.
	[[nodiscard]] auto isDefiniteForm() const { return definiteForm; }
	[[nodiscard]] auto isLandless() const { return landless; }

	void setDeJureLiege(const std::string& theLiege) { deJureLiege = theLiege; }
	void clearNestedTitles() { nestedTitles.clear(); } // once the loader has them, we don't need to hold on to them twice.

  private:
	void registerKeys(const commonItems::Color::Factory& colorFactory);

	std::string name;
	std::optional<commonItems::Color> color;
	std::optional<std::string> capital;
	std::optional<int> provinceID;
	std::optional<std::string> deJureLiege;
	std::vector<std::string> deJureVassals;
	std::vector<std::shared_ptr<LandedTitle>> nestedTitles;
	std::map<std::string, std::string> culturalNames;
	bool definiteForm = false;
	bool landless = false;
};
} // namespace CK3

#endif // CK3_LANDED_TITLE_H
