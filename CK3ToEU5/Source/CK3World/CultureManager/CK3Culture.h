#ifndef CK3_CULTURE_H
#define CK3_CULTURE_H
#include "Color.h"
#include "Date.h"
#include "Parser.h"
#include <optional>
#include <set>
#include <vector>

/* culture_manager={ cultures={ 5={ culture_template="levantine" name="levantine" heritage=heritage_arabic language=language_arabic
 *                                  ethos=ethos_spiritual traditions={ ... } name_list=name_list_levantine parents={ 4 193 } ... } } }
 *
 * Base cultures carry culture_template, and their name is just the template key again. Hybrids and divergences made in game have
 * no template; their name is whatever the game or the player called them, already localized ("Austrian", "Swiss", "Bob").
 * We keep the raw stuff here - heritage, language, ethos, traditions, name lists, parents - and leave the decision whether a culture
 * maps to something in EU5 or needs to be generated to the EU5 side, which knows EU5's cultures.
 */

namespace CK3
{
class Culture: commonItems::parser
{
  public:
	using commonItems::parser::foundScalar;
	Culture() = default;
	Culture(std::istream& theStream, long long theID, const commonItems::Color::Factory& colorFactory);

	[[nodiscard]] auto getID() const { return ID; }
	[[nodiscard]] const auto& getTemplate() const { return cultureTemplate; } // only base cultures have these.
	[[nodiscard]] const auto& getName() const { return name; }
	[[nodiscard]] const auto& getHeritage() const { return heritage; }
	[[nodiscard]] const auto& getLanguage() const { return language; }
	[[nodiscard]] const auto& getEthos() const { return ethos; }
	[[nodiscard]] const auto& getMartialCustom() const { return martialCustom; }
	[[nodiscard]] const auto& getTraditions() const { return traditions; }
	[[nodiscard]] const auto& getNameLists() const { return nameLists; } // "polish", without the name_list_ prefix.
	[[nodiscard]] const auto& getParentIDs() const { return parentIDs; }
	[[nodiscard]] const auto& getColor() const { return color; }
	[[nodiscard]] const auto& getCreationDate() const { return creationDate; }
	[[nodiscard]] const auto& getHeadID() const { return headID; }
	[[nodiscard]] bool isDynamic() const { return !cultureTemplate; } // made in game, hybrid or divergent.
	[[nodiscard]] bool isHybrid() const { return isDynamic() && parentIDs.size() > 1; }
	[[nodiscard]] bool isDivergent() const { return isDynamic() && parentIDs.size() == 1; }

	// linked data
	[[nodiscard]] const auto& getParents() const { return parents; }
	[[nodiscard]] const auto& getLocalizedNames() const { return localizedNames; } // language -> name

	void setParents(const std::vector<std::shared_ptr<Culture>>& theParents) { parents = theParents; }
	void setLocalizedNames(const std::map<std::string, std::string>& theNames) { localizedNames = theNames; }

  private:
	void registerKeys(const commonItems::Color::Factory& colorFactory);

	long long ID = 0;
	std::optional<std::string> cultureTemplate;
	std::string name;
	std::string heritage;
	std::string language;
	std::string ethos;
	std::string martialCustom;
	std::vector<std::string> traditions; // in order, as we may want the first ones first.
	std::set<std::string> nameLists;
	std::vector<long long> parentIDs;
	std::optional<commonItems::Color> color;
	date creationDate;
	std::optional<long long> headID;

	std::vector<std::shared_ptr<Culture>> parents;
	std::map<std::string, std::string> localizedNames;
};
} // namespace CK3

#endif // CK3_CULTURE_H
