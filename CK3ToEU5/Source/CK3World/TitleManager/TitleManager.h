#ifndef CK3_TITLE_MANAGER_H
#define CK3_TITLE_MANAGER_H
#include "Color.h"
#include "Parser.h"
#include "Title.h"
#include <functional>
#include <map>

/* landed_titles={ dynamic_templates={ { key="x_d_mc_0" tier=duchy } } landed_titles={ 202={ ... } 203=none } }
 *
 * Holds all titles from the save, by name, and does both the linking and the heavy lifting of shaping the CK3 realms into
 * something EU5 can use: HRE and empire shattering, finding independents, splitting off big vassals, gathering counties.
 * World calls the steps one by one, in the order they are declared below.
 */

namespace mappers
{
class ShatterEmpiresMapper;
}

namespace CK3
{
class CharacterManager;
class CoatOfArmsManager;
class CountyManager;
class LandedTitlesLoader;
class LocalizationLoader;
class ProvinceManager;
class TitleManager: commonItems::parser
{
  public:
	TitleManager() = default;

	void loadTitles(std::istream& theStream, const commonItems::Color::Factory& colorFactory);

	[[nodiscard]] const auto& getTitles() const { return titles; }
	[[nodiscard]] std::shared_ptr<Title> getTitle(const std::string& titleName) const;
	[[nodiscard]] std::shared_ptr<Title> getTitleByID(long long theID) const;
	[[nodiscard]] const auto& getIndependentTitles() const { return independentTitles; }
	[[nodiscard]] const auto& getHRETitle() const { return hreTitle; }
	[[nodiscard]] const auto& getCelestialTitle() const { return celestialTitle; }

	// linking
	void linkTitles();
	void relinkDeFactoVassals() const;
	void linkCapitals() const;
	void linkCharacters(const CharacterManager& characterManager) const;
	void linkCoats(const CoatOfArmsManager& coatManager) const;
	void linkLandedTitles(const LandedTitlesLoader& landedTitlesLoader) const;
	void linkProvinces(const ProvinceManager& provinceManager) const;
	void linkCountyDetails(const CountyManager& countyManager) const;
	void localizeTitles(const LocalizationLoader& localizationLoader, bool useCulturalNames) const;

	// processing, in this order
	void flagHREProvinces(const std::optional<std::string>& hreTitleName);
	void shatterHRE(bool shatterKingdoms) const;
	void shatterEmpires(bool onlyListedEmpires, bool shatterKingdoms, const mappers::ShatterEmpiresMapper& shatterEmpiresMapper) const;
	void flagCelestialEmpire();
	void filterIndependentTitles();
	void splitVassals(double splitoffFactor);
	void splitDukesAndUp(); // instead of splitVassals
	// A ruler's independent titles become one realm, his primary title's. A crown that isn't de jure part of it - a king of Castile
	// who is king of Sicily - stays a country of its own with its land, in personal union, if the caller allows the realm unions.
	void formPersonalUnions(const std::function<bool(const Title& realm)>& allowsUnions);
	void gatherCourtierNames(const CharacterManager& characterManager) const;
	void congregateDFCounties() const;
	void congregateDJCounties() const;
	void filterLandlessTitles();
	void setElectors() const;
	[[nodiscard]] std::optional<std::string> locatePlayerTitle(long long playerID) const;

	// for tests and odd jobs
	void addTitle(const std::shared_ptr<Title>& theTitle);

  private:
	void registerKeys(const commonItems::Color::Factory& colorFactory);
	void transcribeDynamicRanks() const;
	int shatterEmpire(const std::shared_ptr<Title>& empire, bool shatterKingdoms) const;
	static void restoreDeJureTies(const std::map<long long, std::shared_ptr<Character>>& afflictedPeople);
	void liberateVassals(const std::map<std::string, std::shared_ptr<Title>>& newIndeps);
	void mergeIntoRealm(const std::shared_ptr<Title>& title, const std::shared_ptr<Title>& realm);
	[[nodiscard]] static bool isDeJureUnder(const std::shared_ptr<Title>& title, const std::shared_ptr<Title>& liege);
	// A kingdom or more that isn't de jure part of the realm, nor the realm of it, and doesn't hold the realm's capital de jure.
	[[nodiscard]] static bool isForeignCrown(const std::shared_ptr<Title>& crown, const std::shared_ptr<Title>& realm);
	// The realm's vassals whose land is mostly the crown's de jure land go to the crown. The realm's capital stays.
	static void moveCrownLands(const std::shared_ptr<Title>& realm, const std::shared_ptr<Title>& crown);
	[[nodiscard]] static std::map<std::string, std::string> localizeAdjectives(const LocalizationLoader& localizationLoader,
		 const std::string& nameKey,
		 const std::string& savedAdjective,
		 const std::map<std::string, std::string>& names);
	[[nodiscard]] static std::optional<std::string> getCulturalNameKey(const Title& title);
	[[nodiscard]] static bool isNamedOtherwiseInSave(const LocalizationLoader& localizationLoader, const Title& title);
	[[nodiscard]] static std::map<std::string, std::string> localizeSavedAdjective(const LocalizationLoader& localizationLoader, const Title& title);

	parser titlesParser;

	std::map<std::string, std::shared_ptr<Title>> titles;
	std::map<long long, std::shared_ptr<Title>> titlesByID;
	std::map<std::string, std::string> dynamicRanks; // x_d_mc_0 -> duchy

	std::map<std::string, std::shared_ptr<Title>> independentTitles;
	std::shared_ptr<Title> hreTitle;
	std::shared_ptr<Title> celestialTitle;
};
} // namespace CK3

#endif // CK3_TITLE_MANAGER_H
