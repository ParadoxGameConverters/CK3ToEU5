#ifndef CULTURE_MAPPING_RULE_H
#define CULTURE_MAPPING_RULE_H
#include "Parser.h"
#include <set>

namespace mappers
{
class CultureMappingRule: commonItems::parser
{
  public:
	CultureMappingRule() = default;
	explicit CultureMappingRule(std::istream& theStream);

	// eu5Geography: every geography name the target location sits in - the location itself, its province, area, region,
	// sub_continent and continent. Empty when we don't know where we are.
	[[nodiscard]] std::optional<std::string> cultureMatch(const std::string& ck3Culture,
		 const std::string& eu5Religion,
		 const std::set<std::string>& eu5Geography,
		 const std::string& eu5OwnerTag) const;

	[[nodiscard]] std::optional<std::string> cultureRegionalMatch(const std::string& ck3Culture,
		 const std::string& eu5Religion,
		 const std::set<std::string>& eu5Geography,
		 const std::string& eu5OwnerTag) const;

	[[nodiscard]] std::optional<std::string> cultureNonRegionalNonReligiousMatch(const std::string& ck3Culture,
		 const std::string& eu5Religion,
		 const std::set<std::string>& eu5Geography,
		 const std::string& eu5OwnerTag) const;

	[[nodiscard]] const auto& getEU5Culture() const { return eu5Culture; }
	[[nodiscard]] const auto& getCK3Cultures() const { return ck3Cultures; }
	[[nodiscard]] const auto& getReligions() const { return religions; }
	[[nodiscard]] const auto& getRegions() const { return regions; }
	[[nodiscard]] const auto& getOwners() const { return owners; }

  private:
	void registerKeys();

	std::string eu5Culture;
	std::set<std::string> ck3Cultures;
	std::set<std::string> religions; // EU5 religions, the ones the population ends up with.
	std::set<std::string> regions;	// any EU5 geography level: location, province, area, region, sub_continent, continent.
	std::set<std::string> owners;		// EU5 tags.
};
} // namespace mappers

#endif // CULTURE_MAPPING_RULE_H
