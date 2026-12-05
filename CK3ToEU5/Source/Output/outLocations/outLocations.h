#ifndef OUT_LOCATIONS_H
#define OUT_LOCATIONS_H
#include "LocationManager/EU5Location.h"
#include "VanillaSetupLoader/VanillaBlock.h"
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <ostream>
#include <vector>

namespace OUT
{
// 06_pops.txt
void outPops(std::ostream& output,
	 const std::map<std::string, EU5::VanillaBlock>& vanillaPops,
	 const std::map<std::string, std::shared_ptr<EU5::Location>>& locations);

// 07_cities_and_buildings.txt: town ranks, then buildings. A building needs an owner tag, so only owned locations get any.
void outCitiesAndBuildings(std::ostream& output,
	 const std::map<std::string, EU5::VanillaBlock>& vanillaLocationSetups,
	 const std::vector<std::pair<std::string, EU5::VanillaBlock>>& vanillaBuildings,
	 const std::map<std::string, std::shared_ptr<EU5::Location>>& locations);

// 14_development.txt, when CK3 says how developed a place is: one additive formula, as vanilla has it. EU5World decides what goes in.
void outDevelopment(std::ostream& output, const std::vector<std::pair<std::string, std::string>>& developmentItems);

// 13_religion.txt: seats of cardinals, then each religion's timed modifiers and saints. Vanilla's survivors only, for now.
void outReligion(std::ostream& output,
	 const std::vector<std::pair<std::string, EU5::VanillaBlock>>& vanillaBuildings,
	 const std::vector<std::pair<std::string, EU5::VanillaBlock>>& vanillaReligions);

void exportLocations(const std::filesystem::path& outputName,
	 const std::map<std::string, EU5::VanillaBlock>& vanillaPops,
	 const std::map<std::string, EU5::VanillaBlock>& vanillaLocationSetups,
	 const std::vector<std::pair<std::string, EU5::VanillaBlock>>& vanillaBuildings,
	 const std::vector<std::pair<std::string, EU5::VanillaBlock>>& vanillaReligiousBuildings,
	 const std::vector<std::pair<std::string, EU5::VanillaBlock>>& vanillaReligions,
	 const std::map<std::string, std::shared_ptr<EU5::Location>>& locations,
	 const std::optional<std::vector<std::pair<std::string, std::string>>>& developmentItems); // none: vanilla development
} // namespace OUT

#endif // OUT_LOCATIONS_H
