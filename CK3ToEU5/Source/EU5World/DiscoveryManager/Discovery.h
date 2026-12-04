#ifndef EU5_DISCOVERY_H
#define EU5_DISCOVERY_H
#include <map>
#include <set>
#include <string>

/* What a country knows of the world when the game starts. Vanilla says it two ways: exploration templates
 * (include = "expl_western_europe", which list discovered regions and sea areas) and explicit lists
 * (discovered_regions = { ... }, discovered_areas, discovered_provinces, discovered_locations). We carry both.
 */

namespace EU5
{
struct Discovery
{
	std::set<std::string> templates;							 // expl_western_europe
	std::map<std::string, std::set<std::string>> lists; // discovered_regions -> { france_region iberia_region }

	void add(const Discovery& other)
	{
		templates.insert(other.templates.begin(), other.templates.end());
		for (const auto& [key, names]: other.lists)
			lists[key].insert(names.begin(), names.end());
	}
	[[nodiscard]] bool empty() const { return templates.empty() && lists.empty(); }
	bool operator==(const Discovery& rhs) const = default;
};
} // namespace EU5

#endif // EU5_DISCOVERY_H
