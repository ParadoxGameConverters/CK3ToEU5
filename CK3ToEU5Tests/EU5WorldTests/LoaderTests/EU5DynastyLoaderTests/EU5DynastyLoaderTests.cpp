#include "EU5DynastyLoader/EU5DynastyLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(EU5World_DynastyLoaderTests, dynastiesAreTheKeysOfTheDynastyManager)
{
	// Trimmed from main_menu/setup/1337/04_dynasties.txt.
	std::stringstream input;
	input << "dynasty_manager = {\n";
	input << "\tdefault_dynasty = { name = { name = default_dynasty } home = vattnajokull }\n";
	input << "\tbjalbo_atten_dynasty = {\n\t\tname = { name = bjalbo_atten_dynasty }\n\t\thome = linkoping\n";
	input << "\t\tmale_names = { name_birger name_eric }\n\t}\n";
	input << "}\n";
	input << "something_else = { not_a_dynasty = { } }\n";
	EU5::DynastyLoader loader;
	loader.loadDynasties(input);

	EXPECT_THAT(loader.getDynasties(), testing::UnorderedElementsAre("default_dynasty", "bjalbo_atten_dynasty"));
}
