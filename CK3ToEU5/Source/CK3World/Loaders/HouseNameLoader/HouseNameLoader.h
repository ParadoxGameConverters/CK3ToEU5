#ifndef CK3_HOUSE_NAME_LOADER_H
#define CK3_HOUSE_NAME_LOADER_H
#include "HouseName.h"
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <map>
#include <optional>

/* Historical houses in the save often carry only their key (key = house_jerome_karling) and no name at all. The name lives in
 * common/dynasty_houses: house_jerome_karling = { name = "dynn_Jerome-Karling" prefix = "dynnp_de" dynasty = 25061 }.
 * Both name and prefix are localization keys, and they must be localized before anyone gets to see them.
 *
 * common/dynasties names its dynasties the same way: japanese_fujiwara = { name = "dynn_Fujiwara" culture = "japanese" }. A dynasty's
 * own house in the save may have been renamed since (the Fujiwara's is Hok-ke by 1326); the dynasty's name stays what it was.
 */

namespace CK3
{
class HouseNameLoader: commonItems::parser
{
  public:
	HouseNameLoader() = default;

	void loadHouseNames(const commonItems::ModFilesystem& modFS, const std::string& folder = "common/dynasty_houses");
	void loadHouseNames(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> getNameForKey(const std::string& houseKey) const;
	[[nodiscard]] std::optional<std::string> getPrefixForKey(const std::string& houseKey) const;
	[[nodiscard]] auto size() const { return houseNames.size(); }

  private:
	void registerKeys();

	std::map<std::string, HouseName> houseNames;
};
} // namespace CK3

#endif // CK3_HOUSE_NAME_LOADER_H
