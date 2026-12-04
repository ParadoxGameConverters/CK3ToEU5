#include "CommonFunctions.h"
#include "RegionManager/RegionManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

// This is a collective test for Area, Region, SuperRegion and RegionManager.

TEST(EU5World_RegionManagerTests, regionMapperCanBeEnabled)
{
	// We start humble, it's a machine.
	EU5::RegionManager theMapper;

	std::stringstream input;
	theMapper.loadRegions(input);
	EXPECT_FALSE(theMapper.locationIsInRegion("location", "region"));
	EXPECT_FALSE(theMapper.regionNameIsValid("region"));
	EXPECT_FALSE(theMapper.getParentProvinceName("location"));
	EXPECT_FALSE(theMapper.getParentAreaName("location"));
	EXPECT_FALSE(theMapper.getParentRegionName("location"));
	EXPECT_FALSE(theMapper.getParentSuperRegionName("location"));
	EXPECT_FALSE(theMapper.getParentContinentName("location"));
}

TEST(EU5World_RegionManagerTests, locationServicesWork)
{
	EU5::RegionManager theMapper;
	std::stringstream input;
	input << "europe = { western_europe = { scandinavian_region = { svealand_area = { uppland_province = { stockholm norrtalje enkoping uppsala kastelholm "
				"tierp heby } } "
				"} } }\n";
	input << "oceania = { australasia = { australia_region = { southwestern_australia_area = { wardandi_province = {wardandi gurbillup nannup manjimup "
				"bibbulman jarrah_karri munite mallee kaniyang "
				"} } } } }\n";
	theMapper.loadRegions(input);

	EXPECT_TRUE(theMapper.locationIsInRegion("mallee", "wardandi_province"));
	EXPECT_TRUE(theMapper.locationIsInRegion("mallee", "southwestern_australia_area"));
	EXPECT_TRUE(theMapper.locationIsInRegion("mallee", "australia_region"));
	EXPECT_TRUE(theMapper.locationIsInRegion("mallee", "australasia"));
	EXPECT_TRUE(theMapper.locationIsInRegion("mallee", "oceania"));

	EXPECT_TRUE(theMapper.locationIsValid("mallee"));
}

TEST(EU5World_RegionManagerTests, locationServicesCorrectlyFail)
{
	EU5::RegionManager theMapper;
	std::stringstream input;
	input << "europe = { western_europe = { scandinavian_region = { svealand_area = { uppland_province = { stockholm norrtalje enkoping uppsala kastelholm "
				"tierp heby } } "
				"} } }\n";
	input << "oceania = { australasia = { australia_region = { southwestern_australia_area = { wardandi_province = {wardandi gurbillup nannup manjimup "
				"bibbulman jarrah_karri munite mallee kaniyang "
				"} } } } }\n";
	theMapper.loadRegions(input);

	EXPECT_FALSE(theMapper.locationIsInRegion("mallee", "uppland_province"));
	EXPECT_FALSE(theMapper.locationIsInRegion("mallee", "svealand_area"));
	EXPECT_FALSE(theMapper.locationIsInRegion("mallee", "scandinavian_region"));
	EXPECT_FALSE(theMapper.locationIsInRegion("mallee", "western_europe"));
	EXPECT_FALSE(theMapper.locationIsInRegion("mallee", "europe"));
	EXPECT_FALSE(theMapper.locationIsInRegion("mallee", "nonsense"));
}

TEST(EU5World_RegionManagerTests, locationServicesFailForNonsense)
{
	EU5::RegionManager theMapper;
	std::stringstream input;
	input << "europe = { western_europe = { scandinavian_region = { svealand_area = { uppland_province = { stockholm norrtalje enkoping uppsala kastelholm "
				"tierp heby } } "
				"} } }\n";
	input << "oceania = { australasia = { australia_region = { southwestern_australia_area = { wardandi_province = {wardandi gurbillup nannup manjimup "
				"bibbulman jarrah_karri munite mallee kaniyang "
				"} } } } }\n";
	theMapper.loadRegions(input);

	EXPECT_FALSE(theMapper.locationIsInRegion("mallee", "nonsense"));
	EXPECT_FALSE(theMapper.locationIsInRegion("nonsense", "europe"));

	EXPECT_FALSE(theMapper.locationIsValid("nonsense"));
}

TEST(EU5World_RegionManagerTests, correctParentLocationsReported)
{
	EU5::RegionManager theMapper;
	std::stringstream input;
	input << "europe = { western_europe = { scandinavian_region = { svealand_area = { uppland_province = { stockholm norrtalje enkoping uppsala kastelholm "
				"tierp heby } } "
				"} } }\n";
	input << "oceania = { australasia = { australia_region = { southwestern_australia_area = { wardandi_province = {wardandi gurbillup nannup manjimup "
				"bibbulman jarrah_karri munite mallee kaniyang "
				"} } } } }\n";
	theMapper.loadRegions(input);

	EXPECT_EQ("uppland_province", *theMapper.getParentProvinceName("norrtalje"));
	EXPECT_EQ("svealand_area", *theMapper.getParentAreaName("norrtalje"));
	EXPECT_EQ("scandinavian_region", *theMapper.getParentRegionName("norrtalje"));
	EXPECT_EQ("western_europe", *theMapper.getParentSuperRegionName("norrtalje"));
	EXPECT_EQ("europe", *theMapper.getParentContinentName("norrtalje"));
	EXPECT_EQ("wardandi_province", *theMapper.getParentProvinceName("nannup"));
	EXPECT_EQ("southwestern_australia_area", *theMapper.getParentAreaName("nannup"));
	EXPECT_EQ("australia_region", *theMapper.getParentRegionName("nannup"));
	EXPECT_EQ("australasia", *theMapper.getParentSuperRegionName("nannup"));
	EXPECT_EQ("oceania", *theMapper.getParentContinentName("nannup"));
}

TEST(EU5World_RegionManagerTests, wrongParentLocationsReturnNullopt)
{
	EU5::RegionManager theMapper;
	std::stringstream input;
	input << "europe = { western_europe = { scandinavian_region = { svealand_area = { uppland_province = { stockholm norrtalje enkoping uppsala kastelholm "
				"tierp heby } } "
				"} } }\n";
	input << "oceania = { australasia = { australia_region = { southwestern_australia_area = { wardandi_province = {wardandi gurbillup nannup manjimup "
				"bibbulman jarrah_karri munite mallee kaniyang "
				"} } } } }\n";
	theMapper.loadRegions(input);

	EXPECT_FALSE(theMapper.getParentProvinceName("nonsense"));
	EXPECT_FALSE(theMapper.getParentAreaName("nonsense"));
	EXPECT_FALSE(theMapper.getParentRegionName("nonsense"));
	EXPECT_FALSE(theMapper.getParentSuperRegionName("nonsense"));
	EXPECT_FALSE(theMapper.getParentContinentName("nonsense"));
}

TEST(EU5World_RegionManagerTests, locationNameValidationWorks)
{
	EU5::RegionManager theMapper;
	std::stringstream input;
	input << "europe = { western_europe = { scandinavian_region = { svealand_area = { uppland_province = { stockholm norrtalje enkoping uppsala kastelholm "
				"tierp heby } } "
				"} } }\n";
	input << "oceania = { australasia = { australia_region = { southwestern_australia_area = { wardandi_province = {wardandi gurbillup nannup manjimup "
				"bibbulman jarrah_karri munite mallee kaniyang "
				"} } } } }\n";
	theMapper.loadRegions(input);

	EXPECT_TRUE(theMapper.regionNameIsValid("uppland_province"));
	EXPECT_TRUE(theMapper.regionNameIsValid("svealand_area"));
	EXPECT_TRUE(theMapper.regionNameIsValid("scandinavian_region"));
	EXPECT_TRUE(theMapper.regionNameIsValid("western_europe"));
	EXPECT_TRUE(theMapper.regionNameIsValid("europe"));
	EXPECT_FALSE(theMapper.regionNameIsValid("nonsense"));
}

TEST(EU5World_RegionManagerTests, byteOrderMarkDoesNotLeakIntoFirstContinent)
{
	EU5::RegionManager theMapper;
	std::stringstream input;
	input << commonItems::utf8BOM; // definitions.txt ships with one.
	input << "europe = { western_europe = { scandinavian_region = { svealand_area = { uppland_province = { stockholm norrtalje } } } } }\n";
	theMapper.loadRegions(input);

	EXPECT_TRUE(theMapper.regionNameIsValid("europe"));
	EXPECT_EQ("europe", theMapper.getParentContinentName("stockholm"));
}

TEST(EU5World_RegionManagerTests, namingFlagsAreNotMistakenForGeography)
{
	EU5::RegionManager theMapper;
	std::stringstream input;
	// EU5 sprinkles this flag on every level, and even among the locations of a province.
	input << "europe = { not_eligible_for_dynamic_country_name = yes western_europe = { not_eligible_for_dynamic_country_name = yes\n";
	input << "\tscandinavian_region = { not_eligible_for_dynamic_country_name = yes finland_area = { not_eligible_for_dynamic_country_name = yes\n";
	input << "\t\ttavastland_province = { not_eligible_for_dynamic_country_name = yes hollola lohja }\n";
	input << "\t\tfinland_province = { abo nystad }\n";
	input << "} } } }\n";
	theMapper.loadRegions(input);

	EXPECT_EQ("tavastland_province", theMapper.getParentProvinceName("hollola"));
	EXPECT_EQ("finland_province", theMapper.getParentProvinceName("abo"));
	EXPECT_EQ("finland_area", theMapper.getParentAreaName("nystad"));
	EXPECT_EQ("europe", theMapper.getParentContinentName("lohja"));
	EXPECT_FALSE(theMapper.locationIsValid("not_eligible_for_dynamic_country_name"));
	EXPECT_FALSE(theMapper.locationIsValid("yes"));
	EXPECT_FALSE(theMapper.regionNameIsValid("not_eligible_for_dynamic_country_name"));
}

TEST(EU5World_RegionManagerTests, locationsDefinedTwiceStayWithTheFirstProvinceWithWarning)
{
	EU5::RegionManager theMapper;
	std::stringstream input;
	// A mod copying a province without removing the original. It happens.
	input << "europe = { western_europe = { scandinavian_region = { svealand_area = { uppland_province = { stockholm uppsala }\n";
	input << "\tmodded_province = { stockholm } } } } }\n";

	std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	theMapper.loadRegions(input);
	std::cout.rdbuf(stdOutBuf);

	EXPECT_EQ("modded_province", theMapper.getParentProvinceName("stockholm")); // map order, modded_ < uppland_
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Location stockholm is defined twice, in modded_province and uppland_province. The first one wins."));
}

TEST(EU5World_RegionManagerTests, locationsInProvinceCanBeListed)
{
	EU5::RegionManager theMapper;
	std::stringstream input;
	input << "europe = { western_europe = { scandinavian_region = { svealand_area = { uppland_province = { stockholm uppsala } } } } }\n";
	theMapper.loadRegions(input);

	EXPECT_THAT(theMapper.getLocationsInProvince("uppland_province"), testing::UnorderedElementsAre("stockholm", "uppsala"));
	EXPECT_TRUE(theMapper.getLocationsInProvince("nonsense_province").empty());
	EXPECT_TRUE(theMapper.locationIsValid("uppsala"));
	EXPECT_FALSE(theMapper.locationIsValid("uppland_province"));
}
