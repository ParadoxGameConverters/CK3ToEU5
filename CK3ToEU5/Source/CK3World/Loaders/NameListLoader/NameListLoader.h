#ifndef CK3_NAME_LIST_LOADER_H
#define CK3_NAME_LIST_LOADER_H
#include "ModLoader/ModFilesystem.h"
#include <map>
#include <optional>
#include <string>
#include <vector>

/* CK3 cultures name their children from name lists in common/culture/name_lists: name_list_saxon = { male_names = { Abo Adalbert }
 * female_names = { 10 = { Ada } 5 = { Bertha } } ... }. The names are localization keys (GO_dke is Gödke), mostly ones that
 * localize to themselves. We keep the lists by their bare name (saxon) and the names' localizations, where CK3 has any.
 */

namespace CK3
{
class LocalizationLoader;

struct NameList
{
	std::vector<std::string> maleNames;
	std::vector<std::string> femaleNames;
};

class NameListLoader
{
  public:
	void loadNameLists(const commonItems::ModFilesystem& modFS);
	void loadNameLists(std::istream& theStream);
	void localizeNames(const LocalizationLoader& localizationLoader);

	[[nodiscard]] std::optional<NameList> getNameList(const std::string& name) const; // saxon, not name_list_saxon
	[[nodiscard]] const auto& getNameLists() const { return nameLists; }
	[[nodiscard]] const auto& getNameLocalizations() const { return nameLocalizations; } // name -> language -> text
	[[nodiscard]] auto size() const { return nameLists.size(); }

  private:
	std::map<std::string, NameList> nameLists;
	std::map<std::string, std::map<std::string, std::string>> nameLocalizations;
};
} // namespace CK3

#endif // CK3_NAME_LIST_LOADER_H
