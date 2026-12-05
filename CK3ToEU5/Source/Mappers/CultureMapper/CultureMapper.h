#ifndef CULTURE_MAPPER_H
#define CULTURE_MAPPER_H
#include "CultureMappingRule.h"
#include "Parser.h"
#include <filesystem>
#include <optional>
#include <string>

/* CultureMapper turns CK3 cultures into EU5 cultures through culture_map.txt, first match wins. Rules can ask for the EU5
 * religion of the population, the EU5 owner tag, and where the location is (any EU5 geography name, from the location itself up to
 * the continent). Whatever no rule catches is a job for the dynamic culture generation (heritage -> culture groups, language ->
 * EU5 language), which is not our concern here: we just say "no idea".
 */

namespace mappers
{
class CultureMapper: commonItems::parser
{
  public:
	CultureMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> cultureMatch(const std::string& ck3Culture,
		 const std::string& eu5Religion,
		 const std::set<std::string>& eu5Geography,
		 const std::string& eu5OwnerTag) const;

	// Only rules with a region qualifier count. Useful when asking "what would this culture be over there".
	[[nodiscard]] std::optional<std::string> cultureRegionalMatch(const std::string& ck3Culture,
		 const std::string& eu5Religion,
		 const std::set<std::string>& eu5Geography,
		 const std::string& eu5OwnerTag) const;

	// Only rules without region and religion qualifiers count. What a culture is, absent any circumstances.
	[[nodiscard]] std::optional<std::string> cultureNonRegionalNonReligiousMatch(const std::string& ck3Culture,
		 const std::string& eu5Religion,
		 const std::set<std::string>& eu5Geography,
		 const std::string& eu5OwnerTag) const;

	[[nodiscard]] bool isMappedCK3Culture(const std::string& ck3Culture) const { return ck3Cultures.contains(ck3Culture); }
	[[nodiscard]] const auto& getEU5Cultures() const { return eu5Cultures; }
	[[nodiscard]] const auto& getRules() const { return cultureMapRules; }

  private:
	void registerKeys();

	std::vector<CultureMappingRule> cultureMapRules;
	std::set<std::string> ck3Cultures; // every CK3 culture some rule mentions
	std::set<std::string> eu5Cultures; // every EU5 culture some rule can produce
};
} // namespace mappers

#endif // CULTURE_MAPPER_H
