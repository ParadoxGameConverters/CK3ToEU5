#include "VanillaSetupLoader/VanillaBlock.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(EU5World_VanillaBlockTests, primitivesDefaultToBlank)
{
	std::stringstream input;
	const EU5::VanillaBlock block(input);

	EXPECT_TRUE(block.getItems().empty());
	EXPECT_FALSE(block.getValue("tag"));
	EXPECT_TRUE(block.getValues("spouse").empty());
	EXPECT_FALSE(block.hasItem("tag"));
}

TEST(EU5World_VanillaBlockTests, simpleValuesCanBeReadAndBlocksAreNotSimple)
{
	std::stringstream input;
	input << "first_name = { name = name_magnus }\n";
	input << "culture = swedish\n";
	input << "nickname = \"Ladulas\"\n";
	input << "spouse = swe_helvig\n";
	input << "spouse = swe_second_wife\n";
	input << "tag = SWE\n";
	const EU5::VanillaBlock block(input);

	EXPECT_EQ("swedish", block.getValue("culture"));
	EXPECT_EQ("Ladulas", block.getValue("nickname")); // unquoted
	EXPECT_EQ("SWE", block.getValue("tag"));
	EXPECT_FALSE(block.getValue("first_name")); // a block, not a value
	EXPECT_TRUE(block.hasItem("first_name"));
	EXPECT_THAT(block.getValues("spouse"), testing::ElementsAre("swe_helvig", "swe_second_wife"));
}

TEST(EU5World_VanillaBlockTests, itemsCanBeDroppedByValue)
{
	std::stringstream input;
	input << "father = fra_philip_iv\n";
	input << "spouse = swe_helvig\n";
	input << "spouse = fra_gone\n";
	EU5::VanillaBlock block(input);

	block.removeItemsWithValue("spouse", "fra_gone");
	block.removeItemsWithValue("father", "nobody"); // no such thing, nothing happens

	EXPECT_EQ("fra_philip_iv", block.getValue("father"));
	EXPECT_THAT(block.getValues("spouse"), testing::ElementsAre("swe_helvig"));
}

TEST(EU5World_VanillaBlockTests, blockWritesBackAsItWasRead)
{
	std::stringstream input;
	input << "first_name = { name = name_magnus }\n";
	input << "tag = SWE\n";
	const EU5::VanillaBlock block(input);

	EXPECT_EQ("swe_magnus = {\n\tfirst_name = { name = name_magnus }\n\ttag = SWE\n}", block.toString("swe_magnus"));
}

TEST(EU5World_VanillaBlockTests, valuesCanBeFoundHoweverDeepTheyAre)
{
	std::stringstream input;
	input << "type = monarchy ruler = swe_magnus ruler_term = { character = nor_hakan start_date = 1299.11.1 } own_control_core = { a b }";
	const EU5::VanillaBlock block(input);

	EXPECT_THAT(block.findValuesDeep({"ruler", "character"}), testing::ElementsAre("swe_magnus", "nor_hakan"));
}

TEST(EU5World_VanillaBlockTests, valuesCanBeSetAndItemsRemoved)
{
	std::stringstream input;
	input << "tag = SWE saint = { character = a } saint = { character = b }";
	EU5::VanillaBlock block(input);

	block.setValue("tag", "GRL");
	block.setValue("culture", "norse");
	block.removeItemsIf([](const std::string& key, const EU5::VanillaBlock& item) {
		return key == "saint" && item.getValue("character") == "a";
	});

	EXPECT_EQ("GRL", block.getValue("tag"));
	EXPECT_EQ("norse", block.getValue("culture"));
	EXPECT_THAT(block.getValues("tag"), testing::ElementsAre("GRL"));
	ASSERT_EQ(3, block.getItems().size());
	EXPECT_EQ("saint", block.getItems()[1].first);
}
