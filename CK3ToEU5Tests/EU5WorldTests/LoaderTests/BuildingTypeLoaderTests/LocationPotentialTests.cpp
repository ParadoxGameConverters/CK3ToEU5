#include "BuildingTypeLoader/BuildingTypeLoader.h"
#include "BuildingTypeLoader/LocationPotential.h"
#include "gtest/gtest.h"
#include <sstream>

namespace
{
const EU5::LocationFacts ironHills{{{"topography", "hills"}, {"vegetation", "woods"}, {"climate", "continental"}, {"raw_material", "iron"}}, false};
const EU5::LocationFacts wheatCoast{{{"topography", "flatland"}, {"vegetation", "farmland"}, {"climate", "mediterranean"}, {"raw_material", "wheat"}}, true};
} // namespace

TEST(EU5World_LocationPotentialTests, theLayOfTheLandAnswers)
{
	const std::string smelters = "= { OR = { raw_material = goods:iron raw_material = goods:copper } }";
	EXPECT_EQ(true, EU5::LocationPotential::evaluate(smelters, ironHills));
	EXPECT_EQ(false, EU5::LocationPotential::evaluate(smelters, wheatCoast));

	// A quarry wants hills that aren't stone already, and no arctic.
	const std::string quarry =
		 "{ OR = { topography = mountains topography = hills } NOT = { raw_material = goods:stone } # comment\n NOT = { climate = arctic } }";
	EXPECT_EQ(true, EU5::LocationPotential::evaluate(quarry, ironHills));
	EXPECT_EQ(false, EU5::LocationPotential::evaluate(quarry, wheatCoast));

	const std::string salt = "{ OR = { vegetation = desert is_coastal = yes } }";
	EXPECT_EQ(false, EU5::LocationPotential::evaluate(salt, ironHills));
	EXPECT_EQ(true, EU5::LocationPotential::evaluate(salt, wheatCoast));

	EXPECT_EQ(false, EU5::LocationPotential::evaluate("{ NOR = { topography = hills climate = arctic } }", ironHills));
}

TEST(EU5World_LocationPotentialTests, whatWeCantAnswerStaysOpenUnlessTheRestSettlesIt)
{
	EXPECT_EQ(std::nullopt, EU5::LocationPotential::evaluate("{ development >= 20 }", ironHills));
	EXPECT_EQ(std::nullopt, EU5::LocationPotential::evaluate("{ market = { is_produced_in_market = goods:horses } }", ironHills));
	EXPECT_EQ(std::nullopt, EU5::LocationPotential::evaluate("{ OR = { is_adjacent_to_lake = yes topography = wetlands } }", ironHills));
	EXPECT_EQ(true, EU5::LocationPotential::evaluate("{ OR = { is_adjacent_to_lake = yes topography = hills } }", ironHills));
	EXPECT_EQ(false, EU5::LocationPotential::evaluate("{ is_market_center = yes topography = mountains }", ironHills));
	EXPECT_EQ(std::nullopt, EU5::LocationPotential::evaluate("{ NOT = { development >= 20 } }", ironHills));
	EXPECT_EQ(std::nullopt, EU5::LocationPotential::evaluate("{ topography = hills }", EU5::LocationFacts{})); // a location we don't know
}

TEST(EU5World_LocationPotentialTests, onlyASureNoRulesABuildingOut)
{
	std::stringstream input;
	input << "local_smelters = { rural_settlement = yes location_potential = { OR = { raw_material = goods:iron } } }\n";
	input << "hospital = { town = yes city = yes location_potential = { development >= 20 } }\n";
	input << "marketplace = { town = yes city = yes }\n";
	EU5::BuildingTypeLoader buildingTypes;
	buildingTypes.loadBuildingTypes(input);

	EXPECT_FALSE(buildingTypes.isRuledOut("local_smelters", ironHills));
	EXPECT_TRUE(buildingTypes.isRuledOut("local_smelters", wheatCoast));
	EXPECT_FALSE(buildingTypes.isRuledOut("hospital", wheatCoast));
	EXPECT_FALSE(buildingTypes.isRuledOut("marketplace", wheatCoast));
}
