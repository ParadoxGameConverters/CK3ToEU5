#ifndef OUT_COUNTRIES_H
#define OUT_COUNTRIES_H
#include "CountryManager/EU5Country.h"
#include "CountrySetupLoader/CountrySetup.h"
#include "VanillaSetupLoader/VanillaCountry.h"
#include <filesystem>
#include <map>
#include <memory>
#include <ostream>

namespace OUT
{
// 10_countries.txt: who owns what, who rules, which templates set the rest.
void outCountrySetup(std::ostream& output, const EU5::Country& country);
// Countries CK3 took all the land of are still tags EU5 knows; they get vanilla's not-present treatment, or EU5 complains every day.
void outCountriesSetup(std::ostream& output,
	 const std::map<std::string, std::shared_ptr<EU5::Country>>& countries,
	 const std::string& currentAge,
	 const std::map<std::string, EU5::VanillaCountry>& absentCountries = {});

// in_game/setup/countries: color, culture and religion of every tag we convert into.
void outCountryDefinition(std::ostream& output, const EU5::Country& country);
// A vanilla country CK3 took all the land of is history now: is_historic, as EU5 asks of a country that doesn't exist at start.
void outHistoricDefinition(std::ostream& output, const std::string& tag, const EU5::CountrySetup& definition);

void exportCountries(const std::filesystem::path& outputName,
	 const std::map<std::string, std::shared_ptr<EU5::Country>>& countries,
	 const std::string& currentAge,
	 const std::map<std::string, EU5::VanillaCountry>& absentCountries,
	 const std::map<std::string, EU5::CountrySetup>& countryDefinitions);
} // namespace OUT

#endif // OUT_COUNTRIES_H
