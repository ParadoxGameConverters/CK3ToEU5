#include "RegionManager/Province.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(EU5World_ProvinceTests, blankProvincesLoadForNoLocations)
{
	std::vector<std::string> locations;
	const EU5::Province newProvince(locations);

	EXPECT_TRUE(newProvince.getLocations().empty());
}

TEST(EU5World_ProvinceTests, locationsCanBeLoaded)
{
	std::vector<std::string> locations = {"a", "b", "c"};
	const EU5::Province newProvince(locations);

	EXPECT_THAT(newProvince.getLocations(), testing::UnorderedElementsAre("a", "b", "c"));
}

TEST(EU5World_ProvinceTests, locationsCanBeFound)
{
	std::vector<std::string> locations = {"a", "b", "c"};
	const EU5::Province newProvince(locations);

	EXPECT_TRUE(newProvince.provinceContainsLocation("a"));
	EXPECT_TRUE(newProvince.provinceContainsLocation("b"));
	EXPECT_TRUE(newProvince.provinceContainsLocation("c"));
}

TEST(EU5World_ProvinceTests, provinceMismatchReturnsFalse)
{
	std::vector<std::string> locations = {"a", "b", "c"};
	const EU5::Province newProvince(locations);

	EXPECT_FALSE(newProvince.provinceContainsLocation("d"));
}

TEST(EU5World_ProvinceTests, locationsCanBeLoadedFromStream)
{
	std::stringstream input;
	input << "= { not_eligible_for_dynamic_country_name = yes a b\tc }"; // flag is not a location.
	const EU5::Province newProvince(input);

	EXPECT_THAT(newProvince.getLocations(), testing::UnorderedElementsAre("a", "b", "c"));
}
