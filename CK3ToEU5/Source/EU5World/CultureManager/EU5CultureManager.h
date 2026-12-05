#ifndef EU5_CULTURE_MANAGER_H
#define EU5_CULTURE_MANAGER_H
#include "Color.h"
#include "CultureMapper/CultureMapper.h"
#include "EU5CultureLoader/CultureLoader.h"
#include "HeritageMapper/HeritageMapper.h"
#include "LanguageMapper/LanguageMapper.h"
#include "NameListLoader/NameListLoader.h"
#include "ReligionMapper/ReligionMapper.h"
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

/* Which EU5 culture and religion a CK3 culture and faith are. Mostly the mappings say so. Where they don't, we look further:
 *
 * A culture CK3 made in game (Walloon, a hybrid, a divergence) or one the mappings don't know (khazar) becomes a culture of its
 * own in EU5: its language and culture groups from the language and heritage mappings, failing those its parent's, and the look
 * (gfx tags) of its parent, or of anyone in its group. CK3's name and color go with it.
 *
 * A new culture with a CK3 name list gets a dialect of its own, of its language: CK3's names for its children, EU5's language for
 * everything else.
 *
 * A faith the mappings don't know (a reformed or heretic one, dynamic_faith_104) follows the faith it was made from, or failing
 * that, its religion's oldest faith that the mappings do know. EU5 religions are too big a thing to make up.
 */

namespace CK3
{
class Culture;
class Faith;
} // namespace CK3

namespace EU5
{
struct NewDialect
{
	std::string key;
	std::string language; // always a language, never a dialect
	std::vector<std::string> maleNames;
	std::vector<std::string> femaleNames;
};

struct NewCulture
{
	std::string key;
	std::string language; // a language or a dialect
	std::optional<commonItems::Color> color;
	std::set<std::string> tags;
	std::vector<std::string> cultureGroups;
	std::map<std::string, std::string> names; // language -> name
};

class CultureManager
{
  public:
	void loadMappers(const mappers::CultureMapper& theCultureMapper,
		 const mappers::ReligionMapper& theReligionMapper,
		 const mappers::LanguageMapper& theLanguageMapper,
		 const mappers::HeritageMapper& theHeritageMapper);
	void loadEU5Cultures(const CultureLoader& cultureLoader);
	void loadNameLists(const CK3::NameListLoader& nameListLoader);

	[[nodiscard]] std::optional<std::string> matchReligion(const CK3::Faith& faith);
	[[nodiscard]] std::optional<std::string> matchCulture(const CK3::Culture& culture,
		 const std::string& eu5Religion,
		 const std::set<std::string>& eu5Geography,
		 const std::string& eu5OwnerTag);

	[[nodiscard]] const auto& getNewCultures() const { return newCultures; }
	[[nodiscard]] const auto& getNewDialects() const { return newDialects; }
	[[nodiscard]] std::map<std::string, std::map<std::string, std::string>> getLocalizations() const;

  private:
	[[nodiscard]] std::optional<std::string> createCulture(const CK3::Culture& culture,
		 const std::string& eu5Religion,
		 const std::set<std::string>& eu5Geography,
		 const std::string& eu5OwnerTag);
	// The language most of an EU5 culture group speaks.
	[[nodiscard]] std::optional<std::string> getGroupLanguage(const std::string& cultureGroup) const;
	// Its own dialect of its language, if CK3 gave it names. Points the culture at the dialect.
	void makeDialect(const CK3::Culture& culture, NewCulture& newCulture);
	[[nodiscard]] std::optional<std::string> findParentCulture(const CK3::Culture& culture,
		 const std::string& eu5Religion,
		 const std::set<std::string>& eu5Geography,
		 const std::string& eu5OwnerTag,
		 int depth);

	mappers::CultureMapper cultureMapper;
	mappers::ReligionMapper religionMapper;
	mappers::LanguageMapper languageMapper;
	mappers::HeritageMapper heritageMapper;
	std::map<std::string, CultureParser> eu5Cultures;

	std::map<long long, std::optional<std::string>> createdCultures; // CK3 culture id -> our new culture, or nothing if we couldn't
	std::vector<NewCulture> newCultures;
	std::vector<NewDialect> newDialects;
	std::map<std::string, std::string> dialectLanguages;								  // EU5 dialect -> language
	std::map<std::string, CK3::NameList> nameLists;										  // CK3 name list -> names
	std::map<std::string, std::map<std::string, std::string>> nameLocalizations; // CK3 name -> language -> text
	std::map<long long, std::optional<std::string>> matchedFaiths;					  // CK3 faith id -> EU5 religion
};
} // namespace EU5

#endif // EU5_CULTURE_MANAGER_H
