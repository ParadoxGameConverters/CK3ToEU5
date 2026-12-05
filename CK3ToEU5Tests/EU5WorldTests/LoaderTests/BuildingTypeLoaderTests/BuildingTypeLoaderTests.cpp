#include "BuildingTypeLoader/BuildingTypeLoader.h"
#include "gtest/gtest.h"
#include <sstream>

namespace
{
EU5::BuildingTypeLoader prepareBuildingTypes()
{
	std::stringstream input;
	input << "@coa_width = 768\n";
	input << "village_granary = { max_levels = 3 rural_settlement = yes town = no city = no unique_production_methods = { x = { town = no } } }\n";
	input << "cathedral = { city = yes }\n";
	input << "banking_office = { rural_settlement = no town = yes city = yes }\n";
	input << "farming_village = { rural_settlement = yes location_potential = { town = no } }\n";
	EU5::BuildingTypeLoader buildingTypes;
	buildingTypes.loadBuildingTypes(input);
	return buildingTypes;
}
} // namespace

TEST(EU5World_BuildingTypeLoaderTests, onlyANoForbids)
{
	const auto buildingTypes = prepareBuildingTypes();

	EXPECT_TRUE(buildingTypes.isAllowed("village_granary", "rural_settlement"));
	EXPECT_FALSE(buildingTypes.isAllowed("village_granary", "town"));
	EXPECT_FALSE(buildingTypes.isAllowed("village_granary", "city"));
	// Says only city = yes; vanilla puts it in towns all the same.
	EXPECT_TRUE(buildingTypes.isAllowed("cathedral", "town"));
	EXPECT_FALSE(buildingTypes.isAllowed("banking_office", "rural_settlement"));
	EXPECT_FALSE(buildingTypes.isAllowed("banking_office", "")); // no rank is the countryside
}

TEST(EU5World_BuildingTypeLoaderTests, unknownBuildingsStandNowhereAndVariablesAreNoBuildings)
{
	const auto buildingTypes = prepareBuildingTypes();

	EXPECT_FALSE(buildingTypes.isAllowed("cluny_abbey", "city"));
	EXPECT_EQ(4, buildingTypes.getForbiddenRanks().size());
}

TEST(EU5World_BuildingTypeLoaderTests, aRuralBuildingThatSaysNothingOfTownsIsRuralOnly)
{
	const auto buildingTypes = prepareBuildingTypes();

	EXPECT_TRUE(buildingTypes.isAllowed("farming_village", "rural_settlement"));
	EXPECT_FALSE(buildingTypes.isAllowed("farming_village", "town"));
	EXPECT_FALSE(buildingTypes.isAllowed("farming_village", "city"));
}
