#ifndef CK3_PROVINCE_H
#define CK3_PROVINCE_H
#include "Parser.h"
#include <set>
#include <vector>

/* A barony's map province, from provinces={ 6={ holding={ type=castle_holding districts={ 16794775 16794774 } holding_district=4653
 *                                                      resource_district=33567714 } province_size_level=1 fort_level=9 } }
 *
 * Since CK3 1.21 buildings are not listed here but live in districts, which live in their own database, as do the buildings.
 * The holding lists its districts by ID (4294967295 marks an empty slot), plus a few specialized ones under their own keys.
 * Once all three databases are in we pull the building types into the province.
 */

namespace CK3
{
class Province: commonItems::parser
{
  public:
	using commonItems::parser::foundScalar;
	Province() = default;
	Province(std::istream& theStream, int theID);

	[[nodiscard]] auto getID() const { return ID; }
	[[nodiscard]] const auto& getHoldingType() const { return holdingType; } // castle_holding, city_holding, tribal_holding... or nothing.
	[[nodiscard]] const auto& getDistrictIDs() const { return districtIDs; }
	[[nodiscard]] auto getProvinceSize() const { return provinceSize; } // 1 is the default, 0 means the save didn't say.
	[[nodiscard]] auto getFortLevel() const { return fortLevel; }
	[[nodiscard]] const auto& getBuildings() const { return buildings; }					  // leveled ones: castle_01, local_bailiffs_2
	[[nodiscard]] const auto& getSpecialBuildings() const { return specialBuildings; } // unique ones: generic_university
	[[nodiscard]] int countBuildings() const;
	[[nodiscard]] static int getBuildingLevel(const std::string& building);

	void addBuilding(const std::string& building);

  private:
	void registerKeys();

	int ID = 0;
	std::string holdingType;
	std::vector<long long> districtIDs;
	int provinceSize = 0;
	int fortLevel = 0;
	std::multiset<std::string> buildings;
	std::vector<std::string> specialBuildings;
};
} // namespace CK3

#endif // CK3_PROVINCE_H
