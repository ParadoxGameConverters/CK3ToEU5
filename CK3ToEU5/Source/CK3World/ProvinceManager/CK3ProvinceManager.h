#ifndef CK3_PROVINCE_MANAGER_H
#define CK3_PROVINCE_MANAGER_H
#include "CK3Province.h"
#include "Parser.h"
#include <map>
#include <optional>

/* Three save blocks make up what's built where since CK3 1.21:
 *   provinces={ 6={ holding={ districts={ 16794775 } holding_district=4653 } } }
 *   districts={ database={ 4653={ buildings={ 0 4294967295 } type=castle_holding_district } } }
 *   buildings={ database={ 0={ type=castle_01 } } }
 * We read them all and then pour the building types down into the provinces.
 */

namespace CK3
{
class ProvinceManager: commonItems::parser
{
  public:
	ProvinceManager() = default;

	void loadProvinces(std::istream& theStream);
	void loadDistricts(std::istream& theStream);
	void loadBuildings(std::istream& theStream);
	void linkBuildings() const;

	[[nodiscard]] const auto& getProvinces() const { return provinces; }
	[[nodiscard]] std::shared_ptr<Province> getProvince(int theID) const;
	[[nodiscard]] std::vector<std::string> getBuildingsInDistrict(long long districtID) const;
	[[nodiscard]] std::optional<std::string> getDistrictType(long long districtID) const;
	[[nodiscard]] auto getDistrictCount() const { return districts.size(); }
	[[nodiscard]] auto getBuildingCount() const { return buildingTypes.size(); }

  private:
	void registerProvinceKeys();
	void registerDistrictKeys();
	void registerBuildingKeys();

	parser databaseParser;

	struct District
	{
		std::string type;
		std::vector<long long> buildingIDs;
	};

	std::map<int, std::shared_ptr<Province>> provinces;
	std::map<long long, District> districts;
	std::map<long long, std::string> buildingTypes;
};
} // namespace CK3

#endif // CK3_PROVINCE_MANAGER_H
