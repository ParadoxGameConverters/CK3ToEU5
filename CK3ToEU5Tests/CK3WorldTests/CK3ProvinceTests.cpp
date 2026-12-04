#include "CountyManager/CountyManager.h"
#include "CultureManager/CK3CultureManager.h"
#include "ProvinceManager/CK3ProvinceManager.h"
#include "ReligionManager/CK3ReligionManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
// Since 1.21 provinces list districts, districts list buildings, and buildings know their type. Anonymised from an 1178 save.
std::stringstream provinceInput()
{
	std::stringstream input;
	input << "6={\n";
	input << "\tholding={\n";
	input << "\t\ttype=castle_holding\n";
	input << "\t\tdistricts={ 16794775 4294967295 }\n";
	input << "\t\tholding_district=4653\n";
	input << "\t\tresource_district=4294967295\n";
	input << "\t}\n";
	input << "\tprovince_size_level=2\n";
	input << "\tfort_level=9\n";
	input << "}\n";
	input << "7={ holding={ districts={ 999 } } }\n";
	input << "8=none\n";
	return input;
}

std::stringstream districtInput()
{
	std::stringstream input;
	input << "database={\n";
	input << "\t4653={ buildings={ 0 1 4294967295 } type=castle_holding_district owner=8289 }\n";
	input << "\t16794775={ buildings={ 2 77 } type=farmland_district }\n";
	input << "\t5=none\n";
	input << "}\n";
	return input;
}

std::stringstream buildingInput()
{
	std::stringstream input;
	input << "database={\n";
	input << "\t0={ type=castle_02 }\n";
	input << "\t1={ type=generic_university fulfilled_trade_good_needs={ } }\n";
	input << "\t2={ type=farm_estates_03 }\n";
	input << "}\n";
	return input;
}
} // namespace

TEST(CK3World_ProvinceTests, provinceCanBeLoaded)
{
	auto input = provinceInput();
	CK3::ProvinceManager manager;
	manager.loadProvinces(input);

	EXPECT_EQ(2, manager.getProvinces().size());
	const auto& province = manager.getProvince(6);
	ASSERT_TRUE(province);
	EXPECT_EQ("castle_holding", province->getHoldingType());
	EXPECT_THAT(province->getDistrictIDs(), testing::ElementsAre(16794775, 4653)); // empty slots skipped.
	EXPECT_EQ(2, province->getProvinceSize());
	EXPECT_EQ(9, province->getFortLevel());
	EXPECT_TRUE(manager.getProvince(7)->getHoldingType().empty());
	EXPECT_FALSE(manager.getProvince(8));
}

TEST(CK3World_ProvinceTests, districtsAndBuildingsCanBeLoaded)
{
	auto districts = districtInput();
	auto buildings = buildingInput();
	CK3::ProvinceManager manager;
	manager.loadDistricts(districts);
	manager.loadBuildings(buildings);

	EXPECT_EQ(2, manager.getDistrictCount());
	EXPECT_EQ(3, manager.getBuildingCount());
	EXPECT_EQ("castle_holding_district", manager.getDistrictType(4653));
	EXPECT_FALSE(manager.getDistrictType(5));
	EXPECT_THAT(manager.getBuildingsInDistrict(4653), testing::ElementsAre("castle_02", "generic_university"));
	EXPECT_THAT(manager.getBuildingsInDistrict(16794775), testing::ElementsAre("farm_estates_03")); // building 77 is missing.
	EXPECT_TRUE(manager.getBuildingsInDistrict(12).empty());
}

TEST(CK3World_ProvinceTests, buildingsAreLinkedIntoProvincesAndCounted)
{
	auto provinces = provinceInput();
	auto districts = districtInput();
	auto buildings = buildingInput();
	CK3::ProvinceManager manager;
	manager.loadProvinces(provinces);
	manager.loadDistricts(districts);
	manager.loadBuildings(buildings);
	manager.linkBuildings();

	const auto& province = manager.getProvince(6);
	EXPECT_THAT(province->getBuildings(), testing::UnorderedElementsAre("castle_02", "farm_estates_03"));
	EXPECT_THAT(province->getSpecialBuildings(), testing::ElementsAre("generic_university"));
	// Levels count (2 + 3), and any number of special buildings adds one.
	EXPECT_EQ(6, province->countBuildings());
	EXPECT_EQ(0, manager.getProvince(7)->countBuildings()); // its district doesn't exist, warned.
}

TEST(CK3World_ProvinceTests, buildingLevelsAreReadFromNames)
{
	EXPECT_EQ(1, CK3::Province::getBuildingLevel("castle_01"));
	EXPECT_EQ(8, CK3::Province::getBuildingLevel("watchtowers_8"));
	EXPECT_EQ(1, CK3::Province::getBuildingLevel("odd_building_x")); // unreadable, warned, counted as one.
	EXPECT_EQ(0, CK3::Province::getBuildingLevel("nounderscore"));
}

TEST(CK3World_CountyTests, countiesCanBeLoaded)
{
	std::stringstream input;
	input << "counties={\n";
	input << "\tc_middlesex={ prosperity=37 prosperity_progress=0 opinion_of_liege=-11 county_control=100 culture=241 rite=0 }\n";
	input << "\tc_essex={ prosperity=18 county_control=41.5 culture=4294967295 rite=4294967295 }\n";
	input << "\tc_gone=none\n";
	input << "}\n";
	CK3::CountyManager manager;
	manager.loadCounties(input);

	EXPECT_EQ(2, manager.getCounties().size());
	const auto& middlesex = manager.getCounty("c_middlesex");
	ASSERT_TRUE(middlesex);
	EXPECT_EQ(37, middlesex->getProsperity());
	EXPECT_EQ(100, middlesex->getCountyControl());
	EXPECT_EQ(241, middlesex->getCultureID());
	EXPECT_EQ(0, middlesex->getRiteID()); // rite 0 is a real rite.
	EXPECT_FALSE(middlesex->isDeJureHRE());

	const auto& essex = manager.getCounty("c_essex");
	EXPECT_DOUBLE_EQ(41.5, essex->getCountyControl());
	EXPECT_FALSE(essex->getCultureID());
	EXPECT_FALSE(essex->getRiteID());
	EXPECT_FALSE(manager.getCounty("c_gone"));
}

TEST(CK3World_CountyTests, culturesAndRitesAreLinkedAndDanglingOnesDropped)
{
	std::stringstream input;
	input << "counties={\n";
	input << "\tc_middlesex={ culture=241 rite=0 }\n";
	input << "\tc_essex={ culture=999 rite=999 }\n";
	input << "}\n";
	CK3::CountyManager manager;
	manager.loadCounties(input);

	std::stringstream cultureInput;
	cultureInput << "cultures={ 241={ culture_template=\"english\" name=\"english\" } }\n";
	CK3::CultureManager cultureManager;
	cultureManager.loadCultures(cultureInput, commonItems::Color::Factory());
	std::stringstream riteInput;
	riteInput << "database={ 0={ rite_type=roman_rite faith=14 } }\n";
	CK3::ReligionManager religionManager;
	religionManager.loadRites(riteInput, commonItems::Color::Factory());

	manager.linkCultures(cultureManager);
	manager.linkRites(religionManager);

	const auto& middlesex = manager.getCounty("c_middlesex");
	ASSERT_TRUE(middlesex->getCulture());
	EXPECT_EQ("english", middlesex->getCulture()->getName());
	ASSERT_TRUE(middlesex->getRite());
	EXPECT_EQ("roman_rite", middlesex->getRite()->getName());

	const auto& essex = manager.getCounty("c_essex");
	EXPECT_FALSE(essex->getCulture());
	EXPECT_FALSE(essex->getCultureID());
	EXPECT_FALSE(essex->getRite());
	EXPECT_FALSE(essex->getRiteID());
}
