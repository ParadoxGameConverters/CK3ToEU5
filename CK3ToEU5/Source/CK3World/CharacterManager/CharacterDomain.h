#ifndef CK3_CHARACTER_DOMAIN_H
#define CK3_CHARACTER_DOMAIN_H
#include "Parser.h"
#include <optional>
#include <set>
#include <vector>

/* landed_data={ domain={ 14661 14239 14662 } laws={ ... } vassal_power_value=453.99 government=steppe_admin_government realm_capital=14662 }
 *
 * What a ruler holds. The first title in the domain is the primary one. Landless titles (mercenaries, cardinals, families) are in here too.
 */

namespace CK3
{
class Title;
class CharacterDomain: commonItems::parser
{
  public:
	CharacterDomain() = default;
	explicit CharacterDomain(std::istream& theStream);

	[[nodiscard]] const auto& getGovernment() const { return government; }
	[[nodiscard]] const auto& getLaws() const { return laws; }
	[[nodiscard]] auto getVassalPowerValue() const { return vassalPowerValue; }
	[[nodiscard]] auto isPowerfulVassal() const { return powerfulVassal; }
	[[nodiscard]] const auto& getRealmCapitalID() const { return realmCapitalID; }
	[[nodiscard]] const auto& getDomainIDs() const { return domainIDs; }

	// linked data
	[[nodiscard]] const auto& getRealmCapital() const { return realmCapital; }
	[[nodiscard]] const auto& getDomain() const { return domain; } // in save order, primary title first.

	void setRealmCapital(const std::shared_ptr<Title>& theCapital) { realmCapital = theCapital; }
	void setDomain(const std::vector<std::shared_ptr<Title>>& theDomain) { domain = theDomain; }
	void dropTitleFromDomain(long long titleID);

  private:
	void registerKeys();

	std::string government;
	std::set<std::string> laws;
	double vassalPowerValue = 0;
	bool powerfulVassal = false;
	std::optional<long long> realmCapitalID;
	std::vector<long long> domainIDs;

	std::shared_ptr<Title> realmCapital;
	std::vector<std::shared_ptr<Title>> domain;
};
} // namespace CK3

#endif // CK3_CHARACTER_DOMAIN_H
