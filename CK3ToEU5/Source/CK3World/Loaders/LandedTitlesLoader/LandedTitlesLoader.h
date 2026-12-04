#ifndef CK3_LANDED_TITLES_LOADER_H
#define CK3_LANDED_TITLES_LOADER_H
#include "Color.h"
#include "LandedTitle.h"
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <map>
#include <set>

/* Reads common/landed_titles from CK3 and the mods, and flattens the nested definitions into one map, by title name.
 * Imperator:Rome -> CK3 converted mods replace_path the entire folder, and the ModFilesystem takes care of that for us.
 * A title defined twice (a mod overriding a single vanilla file, say) is taken from the last definition we see.
 */

namespace CK3
{
class LandedTitlesLoader: commonItems::parser
{
  public:
	LandedTitlesLoader() = default;

	void loadLandedTitles(const commonItems::ModFilesystem& modFS, const commonItems::Color::Factory& colorFactory);
	void loadLandedTitles(std::istream& theStream, const commonItems::Color::Factory& colorFactory);

	[[nodiscard]] const auto& getLandedTitles() const { return landedTitles; }
	[[nodiscard]] std::shared_ptr<LandedTitle> getLandedTitle(const std::string& titleName) const;

	// De jure clay. These walk the nesting downwards and collect what's at the bottom.
	[[nodiscard]] std::set<std::string> getDeJureCounties(const std::string& titleName) const;
	[[nodiscard]] std::set<int> getProvinceIDs(const std::string& titleName) const;

  private:
	void registerKeys(const commonItems::Color::Factory& colorFactory);
	void fileTitle(const std::shared_ptr<LandedTitle>& theTitle);

	std::map<std::string, std::shared_ptr<LandedTitle>> landedTitles;
};
} // namespace CK3

#endif // CK3_LANDED_TITLES_LOADER_H
