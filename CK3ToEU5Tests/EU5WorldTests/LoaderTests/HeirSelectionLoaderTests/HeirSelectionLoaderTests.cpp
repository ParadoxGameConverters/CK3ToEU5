#include "HeirSelectionLoader/HeirSelectionLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(EU5World_HeirSelectionLoaderTests, electionsFromTheClergyAreSpecialSuccessions)
{
	std::stringstream input;
	input << "cognatic_primogeniture = { allow_female = yes }\n";
	input << "theocratic_elective = { custom_tags = { empty_heir_religion_law } }\n";
	input << "papal_election = { custom_tags = { some_other_tag empty_heir_religion_law } }\n";
	input << "tribal_oldest_male = { custom_tags = { some_other_tag } }\n";
	EU5::HeirSelectionLoader loader;
	loader.loadHeirSelections(input);

	EXPECT_THAT(loader.getHeirSelections(),
		 testing::UnorderedElementsAre("cognatic_primogeniture", "theocratic_elective", "papal_election", "tribal_oldest_male"));
	EXPECT_TRUE(loader.hasSpecialSuccession("theocratic_elective"));
	EXPECT_TRUE(loader.hasSpecialSuccession("papal_election"));
	EXPECT_FALSE(loader.hasSpecialSuccession("cognatic_primogeniture"));
	EXPECT_FALSE(loader.hasSpecialSuccession("tribal_oldest_male"));
	EXPECT_FALSE(loader.hasSpecialSuccession("nonsense"));
}

TEST(EU5World_HeirSelectionLoaderTests, aLaterDefinitionHasTheLastWord)
{
	std::stringstream input;
	input << "theocratic_elective = { custom_tags = { empty_heir_religion_law } }\n";
	input << "theocratic_elective = { allow_female = yes }\n"; // A mod made it hereditary.
	EU5::HeirSelectionLoader loader;
	loader.loadHeirSelections(input);

	EXPECT_FALSE(loader.hasSpecialSuccession("theocratic_elective"));
}
