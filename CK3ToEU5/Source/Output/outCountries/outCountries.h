#ifndef OUT_COUNTRIES_H
#define OUT_COUNTRIES_H
#include "CountryManager/EU5Country.h"
#include <filesystem>
#include <map>
#include <memory>
#include <ostream>

namespace OUT
{
// 10_countries.txt: who owns what, who rules, which templates set the rest.
void outCountrySetup(std::ostream& output, const EU5::Country& country);
void outCountriesSetup(std::ostream& output, const std::map<std::string, std::shared_ptr<EU5::Country>>& countries, const std::string& currentAge);

// in_game/setup/countries: color, culture and religion of every tag we convert into.
void outCountryDefinition(std::ostream& output, const EU5::Country& country);

void exportCountries(const std::filesystem::path& outputName,
	 const std::map<std::string, std::shared_ptr<EU5::Country>>& countries,
	 const std::string& currentAge);
} // namespace OUT

#endif // OUT_COUNTRIES_H
