#ifndef EU5_AGREEMENT_H
#define EU5_AGREEMENT_H
#include "Date.h"
#include <optional>
#include <string>
#include <vector>

/* What we write into 12_diplomacy.txt and 15_international_organizations.txt. EU5 knows subjects as dependencies with a
 * subject_type (vassal, fiefdom, tributary, dominion...), and the HRE, the Church and the Middle Kingdom as organizations.
 */

namespace EU5
{
struct Agreement
{
	std::string type = "dependency";
	std::string first;  // overlord
	std::string second; // subject
	std::string subjectType;
	std::optional<date> startDate;
	bool operator==(const Agreement& rhs) const = default;
};

struct InternationalOrganization
{
	std::string type; // hre, catholic_church, middle_kingdom, tribal_confederation...
	std::vector<std::string> members;
	std::string leader;
	std::optional<date> creationDate;
	std::vector<std::pair<std::string, std::vector<std::string>>> roles; // emperor = { UBV } elector = { BOH SWB } free_city = { ... }
	std::vector<std::string> regions;												// The Middle Kingdom claims China by region.
	std::vector<std::string> locations;												// The HRE's lands, as a plain location list.
	std::vector<std::string> laws;
	std::vector<std::pair<std::string, std::string>> variables; // imperial_authority = 5, religion = religion:orthodox
};
} // namespace EU5

#endif // EU5_AGREEMENT_H
