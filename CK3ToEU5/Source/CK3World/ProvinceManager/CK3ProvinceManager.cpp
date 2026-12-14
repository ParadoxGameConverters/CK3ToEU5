#include "CK3ProvinceManager.h"
#include "CK3Building.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <ranges>

void CK3::ProvinceManager::loadProvinces(std::istream& theStream)
{
	registerProvinceKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::ProvinceManager::loadDistricts(std::istream& theStream)
{
	registerDistrictKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	databaseParser.clearRegisteredKeywords();
}

void CK3::ProvinceManager::loadBuildings(std::istream& theStream)
{
	registerBuildingKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	databaseParser.clearRegisteredKeywords();
}

void CK3::ProvinceManager::registerProvinceKeys()
{
	registerRegex(commonItems::integerRegex, [this](const std::string& provinceID, std::istream& theStream) {
		const auto newProvince = std::make_shared<Province>(theStream, std::stoi(provinceID));
		if (newProvince->foundScalar())
			return;
		provinces[newProvince->getID()] = newProvince;
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void CK3::ProvinceManager::registerDistrictKeys()
{
	// districts = { database = { 12 = { buildings = { 3 4294967295 } type = castle_holding_district owner = 8289 } } }
	registerKeyword("database", [this](std::istream& theStream) {
		databaseParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	databaseParser.registerRegex(commonItems::integerRegex, [this](const std::string& districtID, std::istream& theStream) {
		const District newDistrict(theStream);
		if (newDistrict.foundScalar())
			return;
		districts[std::stoll(districtID)] = newDistrict;
	});
	databaseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void CK3::ProvinceManager::registerBuildingKeys()
{
	// buildings = { database = { 3 = { type = castle_01 fulfilled_trade_good_needs = { ... } } } }
	registerKeyword("database", [this](std::istream& theStream) {
		databaseParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	databaseParser.registerRegex(commonItems::integerRegex, [this](const std::string& buildingID, std::istream& theStream) {
		const Building newBuilding(theStream);
		if (!newBuilding.getType().empty())
			buildingTypes[std::stoll(buildingID)] = newBuilding.getType();
	});
	databaseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::shared_ptr<CK3::Province> CK3::ProvinceManager::getProvince(const int theID) const
{
	if (const auto& provinceItr = provinces.find(theID); provinceItr != provinces.end())
		return provinceItr->second;
	return nullptr;
}

std::vector<std::string> CK3::ProvinceManager::getBuildingsInDistrict(const long long districtID) const
{
	std::vector<std::string> types;
	const auto& districtItr = districts.find(districtID);
	if (districtItr == districts.end())
		return types;
	for (const auto buildingID: districtItr->second.getBuildingIDs())
		if (const auto& buildingItr = buildingTypes.find(buildingID); buildingItr != buildingTypes.end())
			types.emplace_back(buildingItr->second);
	return types;
}

std::optional<std::string> CK3::ProvinceManager::getDistrictType(const long long districtID) const
{
	if (const auto& districtItr = districts.find(districtID); districtItr != districts.end())
		return districtItr->second.getType();
	return std::nullopt;
}

void CK3::ProvinceManager::linkBuildings() const
{
	auto buildingCounter = 0;
	auto missingDistricts = 0;
	auto missingBuildings = 0;
	for (const auto& province: provinces | std::views::values)
	{
		for (const auto districtID: province->getDistrictIDs())
		{
			const auto& districtItr = districts.find(districtID);
			if (districtItr == districts.end())
			{
				++missingDistricts;
				continue;
			}
			for (const auto buildingID: districtItr->second.getBuildingIDs())
			{
				const auto& buildingItr = buildingTypes.find(buildingID);
				if (buildingItr == buildingTypes.end())
				{
					++missingBuildings;
					continue;
				}
				province->addBuilding(buildingItr->second);
				++buildingCounter;
			}
		}
	}
	if (missingDistricts > 0)
		Log(LogLevel::Warning) << missingDistricts << " districts referenced by provinces have no definition in districts={} section of the save game!";
	if (missingBuildings > 0)
		Log(LogLevel::Warning) << missingBuildings << " buildings referenced by districts have no definition in buildings={} section of the save game!";
	Log(LogLevel::Info) << "<> " << buildingCounter << " buildings linked into provinces.";
}
