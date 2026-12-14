#ifndef CK3_RITE_H
#define CK3_RITE_H
#include "Color.h"
#include "Parser.h"
#include <optional>
#include <vector>

/* rites={ database={ 0={ rite_type=roman_rite faith=14 head_of_rite=53886 origin_rite=4294967295
 *                        data={ tag="roman_rite" name="Roman Rite" color=rgb { 204 204 153 } tenet=... doctrine=... } } } }
 *
 * This is what characters (rite=34) and counties (rite=0) follow since CK3 1.20, and what we convert into EU5 religions.
 * Everything religious about it, beyond its own name, color and doctrines, comes from its faith: ask the faith for the
 * religion and the religious head. A rite ID looked up among the faiths finds the wrong faith or none, and then nobody believes in anything.
 */

namespace CK3
{
class Faith;
class Religion;
class Rite: commonItems::parser
{
  public:
	using commonItems::parser::foundScalar;
	Rite() = default;
	Rite(std::istream& theStream, long long theID, const commonItems::Color::Factory& colorFactory);

	[[nodiscard]] auto getID() const { return ID; }
	[[nodiscard]] const auto& getName() const { return tag; } // roman_rite
	[[nodiscard]] const auto& getTemplate() const { return riteTemplate; }
	[[nodiscard]] const auto& getCustomName() const { return customName; } // Roman Rite
	[[nodiscard]] const auto& getCustomAdjective() const { return customAdjective; }
	[[nodiscard]] const auto& getAdherent() const { return adherent; }
	[[nodiscard]] const auto& getAdherentPlural() const { return adherentPlural; }
	[[nodiscard]] const auto& getDescription() const { return description; }
	[[nodiscard]] const auto& getIcon() const { return icon; }
	[[nodiscard]] const auto& getColor() const { return color; }
	[[nodiscard]] const auto& getDoctrines() const { return doctrines; }
	[[nodiscard]] const auto& getFaithID() const { return faithID; }
	[[nodiscard]] const auto& getOriginRiteID() const { return originRiteID; } // what it branched off from, if anything.
	[[nodiscard]] const auto& getHeadOfRiteID() const { return headOfRiteID; } // a character.

	// linked data
	[[nodiscard]] const auto& getFaith() const { return faith; }
	[[nodiscard]] std::shared_ptr<Religion> getReligion() const; // through the faith.

	void setFaith(const std::shared_ptr<Faith>& theFaith) { faith = theFaith; }

  private:
	void registerKeys(const commonItems::Color::Factory& colorFactory);

	long long ID = 0;
	std::string tag;
	std::string riteTemplate;
	std::string customName;
	std::string customAdjective;
	std::string adherent;
	std::string adherentPlural;
	std::string description;
	std::string icon;
	std::optional<commonItems::Color> color;
	std::vector<std::string> doctrines;
	std::optional<long long> faithID;
	std::optional<long long> originRiteID;
	std::optional<long long> headOfRiteID;

	std::shared_ptr<Faith> faith;
};
} // namespace CK3

#endif // CK3_RITE_H
