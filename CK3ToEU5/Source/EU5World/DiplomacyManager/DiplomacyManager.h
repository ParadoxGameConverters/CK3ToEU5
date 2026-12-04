#ifndef EU5_DIPLOMACY_MANAGER_H
#define EU5_DIPLOMACY_MANAGER_H
#include "Date.h"
#include "EU5Agreement.h"
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

/* Who answers to whom. A vassal CK3 split off its liege's realm stays that liege's vassal in EU5; a CK3 tributary pays tribute
 * in EU5 too. A realm answers to one overlord at most, and never to its own subject.
 * The Holy Roman Empire, the Catholic Church and the Middle Kingdom are organizations in EU5; we build them from
 * whoever holds them in CK3. Vanilla's own versions went with the vanilla countries CK3's lands replaced.
 */

namespace CK3
{
class Title;
}

namespace EU5
{
class Country;

class DiplomacyManager
{
  public:
	void importSubjects(const std::map<std::string, std::shared_ptr<Country>>& countries, const date& startDate);
	void importHRE(const std::shared_ptr<CK3::Title>& hreTitle, const std::map<std::string, std::shared_ptr<Country>>& countries);
	void importCatholicChurch(const std::map<std::string, std::shared_ptr<Country>>& countries);
	void importMiddleKingdom(const std::shared_ptr<CK3::Title>& celestialTitle, const std::map<std::string, std::shared_ptr<Country>>& countries);

	[[nodiscard]] const auto& getAgreements() const { return agreements; }
	[[nodiscard]] const auto& getInternationalOrganizations() const { return internationalOrganizations; }

	// Title name -> tag, for the realms that made it to EU5.
	[[nodiscard]] static std::map<std::string, std::string> getTitleTags(const std::map<std::string, std::shared_ptr<Country>>& countries);
	// Not its own overlord, not anyone.s subject yet, and not the overlord of its overlord, however far up.
	[[nodiscard]] static bool canBecomeSubject(const std::string& subject, const std::string& overlord, const std::map<std::string, std::string>& overlords);

  private:
	std::vector<Agreement> agreements;
	std::vector<InternationalOrganization> internationalOrganizations;
	std::map<std::string, std::string> overlords; // subject -> overlord
};
} // namespace EU5

#endif // EU5_DIPLOMACY_MANAGER_H
