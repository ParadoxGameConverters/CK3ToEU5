#ifndef OUT_DIPLOMACY_H
#define OUT_DIPLOMACY_H
#include "ArmyManager/ArmyManager.h"
#include "DiplomacyManager/EU5Agreement.h"
#include "VanillaSetupLoader/VanillaBlock.h"
#include <filesystem>
#include <ostream>
#include <vector>

namespace OUT
{
// 12_diplomacy.txt
void outDiplomacy(std::ostream& output,
	 const std::vector<std::pair<std::string, EU5::VanillaBlock>>& vanillaRelations,
	 const std::vector<EU5::Agreement>& agreements);
// 15_international_organizations.txt
void outInternationalOrganization(std::ostream& output, const EU5::InternationalOrganization& organization);
void outInternationalOrganizations(std::ostream& output,
	 const std::vector<EU5::VanillaBlock>& vanillaOrganizations,
	 const std::vector<EU5::InternationalOrganization>& organizations);
// 23_colonies.txt: vanilla's survivors.
void outVanillaManager(std::ostream& output, const std::string& managerName, const std::vector<std::pair<std::string, EU5::VanillaBlock>>& vanillaBlocks);
// 16_wars.txt: vanilla's surviving wars and truces, then CK3's.
void outWar(std::ostream& output, const EU5::War& war, int ordinal);
void outWars(std::ostream& output,
	 const std::vector<std::pair<std::string, EU5::VanillaBlock>>& vanillaWars,
	 const std::vector<EU5::War>& wars,
	 const std::vector<EU5::Truce>& truces);
// 27_armies.txt: vanilla's survivors and the armies of those at war in CK3.
void outArmies(std::ostream& output, const std::vector<std::pair<std::string, EU5::VanillaBlock>>& vanillaArmies, const std::vector<EU5::Army>& armies);

void exportDiplomacy(const std::filesystem::path& outputName,
	 const std::vector<std::pair<std::string, EU5::VanillaBlock>>& vanillaRelations,
	 const std::vector<EU5::Agreement>& agreements,
	 const std::vector<EU5::VanillaBlock>& vanillaOrganizations,
	 const std::vector<EU5::InternationalOrganization>& organizations,
	 const std::vector<std::pair<std::string, EU5::VanillaBlock>>& vanillaColonies,
	 const std::vector<std::pair<std::string, EU5::VanillaBlock>>& vanillaArmies,
	 const std::vector<EU5::Army>& armies);
void exportWars(const std::filesystem::path& outputName,
	 const std::vector<std::pair<std::string, EU5::VanillaBlock>>& vanillaWars,
	 const std::vector<EU5::War>& wars,
	 const std::vector<EU5::Truce>& truces);
} // namespace OUT

#endif // OUT_DIPLOMACY_H
