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
		 testing::UnorderedElementsAre(testing::Key("cognatic_primogeniture"),
			  testing::Key("theocratic_elective"),
			  testing::Key("papal_election"),
			  testing::Key("tribal_oldest_male")));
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

TEST(EU5World_HeirSelectionLoaderTests, hereditarySelectionsSayWhichChildComesFirst)
{
	std::stringstream input;
	input << "cognatic_primogeniture = { allow_female = yes allow_children = yes traverse_family_tree = yes sibling_score = {\n";
	input << "	if = { limit = { exists = root } add = { desc = \"HEIR_SELECTION_MALE_DESC\" if = { limit = { is_female = no } value = 100 } }\n";
	input << "		add = { desc = \"HEIR_SELECTION_OLDER_HEIR_DESC\" value = character_age } }\n";
	input << "	else = { add = { desc = \"HEIR_SELECTION_IS_UNSUITED_TO_RULE_DESC\" value = -1000 } } } }\n";
	input << "youngest_child = { allow_children = yes traverse_family_tree = yes\n";
	input << "	sibling_score = { add = { desc = \"HEIR_SELECTION_YOUNGER_HEIR_DESC\" value = 100 subtract = character_age } } }\n";
	EU5::HeirSelectionLoader loader;
	loader.loadHeirSelections(input);

	const auto& cognatic = loader.getHeirSelection("cognatic_primogeniture");
	ASSERT_TRUE(cognatic);
	EXPECT_TRUE(cognatic->isHereditary());
	EXPECT_TRUE(cognatic->isAllowed(true));
	EXPECT_TRUE(cognatic->isAllowed(false));
	EXPECT_TRUE(cognatic->prefersMales());
	EXPECT_FALSE(cognatic->prefersYounger());

	const auto& youngest = loader.getHeirSelection("youngest_child");
	ASSERT_TRUE(youngest);
	EXPECT_TRUE(youngest->isHereditary());
	EXPECT_FALSE(youngest->isAllowed(true)); // EU5 lets women inherit only where it says so
	EXPECT_FALSE(youngest->prefersMales());
	EXPECT_TRUE(youngest->prefersYounger());

	EXPECT_FALSE(loader.getHeirSelection("nonsense"));
}

TEST(EU5World_HeirSelectionLoaderTests, skillsElectionsAndGrownUpsOnlyAreNotHereditary)
{
	std::stringstream input;
	input << "mamluk_succesion = { allow_children = yes traverse_family_tree = yes sibling_score = {\n";
	input << "	add = { desc = \"HEIR_SELECTION_OLDER_HEIR_DESC\" value = character_age } add = { desc = \"HEIR_SELECTION_ADM_DESC\" value = adm } } }\n";
	input << "elective_succession = { use_election = yes allow_children = yes calc = { add = { desc = \"HEIR_SELECTION_OLDER_HEIR_DESC\" } } }\n";
	input << "adults_only = { traverse_family_tree = yes sibling_score = { add = { desc = \"HEIR_SELECTION_OLDER_HEIR_DESC\" value = 1 } } }\n";
	EU5::HeirSelectionLoader loader;
	loader.loadHeirSelections(input);

	EXPECT_FALSE(loader.getHeirSelection("mamluk_succesion")->isHereditary());
	EXPECT_FALSE(loader.getHeirSelection("elective_succession")->isHereditary());
	EXPECT_FALSE(loader.getHeirSelection("adults_only")->isHereditary());
}
