#ifndef COUNTRY_TEMPLATE_MAPPING_H
#define COUNTRY_TEMPLATE_MAPPING_H
#include "Parser.h"
#include <optional>
#include <set>

namespace mappers
{
// What a converted country is, for picking its setup template.
struct CountryProfile
{
	std::string government;				// monarchy
	std::string religion;				// catholic
	std::string religionGroup;			// christian
	std::set<std::string> geography; // its capital and everything above it: paris, ile_de_france_area, ..., western_europe, europe
	bool coastal = false;				// any of its locations has a port
};

class CountryTemplateMapping: commonItems::parser
{
  public:
	CountryTemplateMapping() = default;
	explicit CountryTemplateMapping(std::istream& theStream);

	// Every condition the link has must hold; one it doesn't have holds for anyone.
	[[nodiscard]] bool matches(const CountryProfile& profile) const;

	[[nodiscard]] const auto& getTemplate() const { return countryTemplate; }

  private:
	void registerKeys();

	std::string countryTemplate;
	std::set<std::string> governments;
	std::set<std::string> religions;
	std::set<std::string> religionGroups;
	std::set<std::string> geography;
	std::optional<bool> coastal;
};
} // namespace mappers

#endif // COUNTRY_TEMPLATE_MAPPING_H
