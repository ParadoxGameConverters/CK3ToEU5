#include "GovernmentTypeLoader/GovernmentTypeLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(EU5World_GovernmentTypeLoaderTests, governmentTypesListTheirHeirSelections)
{
	std::stringstream input;
	input << "monarchy = { use_regnal_number = yes heir_selection = cognatic_primogeniture heir_selection = salic_law }\n";
	input << "tribe = { heir_selection = tribal_oldest_male modifier = { tribal = yes } }\n";
	EU5::GovernmentTypeLoader loader;
	loader.loadGovernmentTypes(input);

	EXPECT_THAT(loader.getGovernmentTypes(),
		 testing::UnorderedElementsAre(testing::Pair("monarchy", testing::UnorderedElementsAre("cognatic_primogeniture", "salic_law")),
			  testing::Pair("tribe", testing::ElementsAre("tribal_oldest_male"))));
	EXPECT_TRUE(loader.mayHaveHeirSelection("monarchy", "salic_law"));
	EXPECT_TRUE(loader.mayHaveHeirSelection("tribe", "tribal_oldest_male"));
	EXPECT_FALSE(loader.mayHaveHeirSelection("tribe", "salic_law"));
}

TEST(EU5World_GovernmentTypeLoaderTests, unknownGovernmentTypesMayHaveAnyHeirSelection)
{
	std::stringstream input("some_mods_government = { use_regnal_number = yes }");
	EU5::GovernmentTypeLoader loader;
	loader.loadGovernmentTypes(input);

	EXPECT_TRUE(loader.mayHaveHeirSelection("some_mods_government", "salic_law")); // It lists none.
	EXPECT_TRUE(loader.mayHaveHeirSelection("nonsense", "salic_law"));
	EXPECT_TRUE(loader.mayHaveHeirSelection("", "salic_law"));
}
