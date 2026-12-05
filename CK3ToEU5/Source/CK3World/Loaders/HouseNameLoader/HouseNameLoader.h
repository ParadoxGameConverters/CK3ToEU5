#ifndef CK3_HOUSE_NAME_LOADER_H
#define CK3_HOUSE_NAME_LOADER_H
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <map>
#include <optional>

/* Historical houses in the save often carry only their key (key = house_jerome_karling) and no name at all. The name lives in
 * common/dynasty_houses: house_jerome_karling = { name = "dynn_Jerome-Karling" prefix = "dynnp_de" dynasty = 25061 }.
 * Both name and prefix are localization keys, and they must be localized before anyone gets to see them.
 */

namespace CK3
{
class HouseNameLoader: commonItems::parser
{
  public:
	HouseNameLoader() = default;

	void loadHouseNames(const commonItems::ModFilesystem& modFS);
	void loadHouseNames(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> getNameForKey(const std::string& houseKey) const;
	[[nodiscard]] std::optional<std::string> getPrefixForKey(const std::string& houseKey) const;
	[[nodiscard]] auto size() const { return houseNames.size(); }

  private:
	void registerKeys();

	struct HouseName
	{
		std::string name;
		std::string prefix;
	};
	std::map<std::string, HouseName> houseNames;
};
} // namespace CK3

#endif // CK3_HOUSE_NAME_LOADER_H
