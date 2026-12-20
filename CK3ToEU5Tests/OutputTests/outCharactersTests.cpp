#include "CommonFunctions.h"
#include "outCharacters/outCharacters.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Output_CharactersTests, characterIsWrittenWithItsFamily)
{
	EU5::Character character("ck3_42");
	auto& details = character.getDetails();
	details.firstNameKey = "name_magnus";
	details.culture = "swedish";
	details.religion = "catholic";
	details.female = false;
	details.adm = 5;
	details.dip = 3;
	details.mil = 7;
	details.birthDate = date("1316.4.1");
	details.dynasty = "ck3_dynasty_7";
	details.father = "ck3_41";
	details.tag = "SWE";

	std::stringstream output;
	OUT::outCharacter(output, character);

	std::stringstream expected;
	expected << "\tck3_42 = {\n";
	expected << "\t\tfirst_name = { name = name_magnus }\n";
	expected << "\t\tculture = swedish\n";
	expected << "\t\treligion = catholic\n";
	expected << "\t\tadm = 5 dip = 3 mil = 7\n";
	expected << "\t\tbirth_date = 1316.4.1\n";
	expected << "\t\tdynasty = ck3_dynasty_7\n";
	expected << "\t\tfather = ck3_41\n";
	expected << "\t\ttag = SWE\n";
	expected << "\t}\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_CharactersTests, vanillaSurvivorsComeBeforeOurs)
{
	std::stringstream vanillaInput;
	vanillaInput << "first_name = { name = name_acamapichtli } tag = AZT";
	const std::vector<std::pair<std::string, EU5::VanillaBlock>> vanillaCharacters{{"azt_acamapichtli", EU5::VanillaBlock(vanillaInput)}};
	const auto character = std::make_shared<EU5::Character>("ck3_42");
	character->getDetails().firstNameKey = "name_magnus";

	std::stringstream output;
	OUT::outCharacters(output, vanillaCharacters, {character});

	const auto& text = output.str();
	ASSERT_THAT(text, testing::HasSubstr("character_db = {\n"));
	EXPECT_LT(text.find("azt_acamapichtli = {"), text.find("ck3_42 = {"));
}

TEST(Output_CharactersTests, dynastiesAddToVanillas)
{
	std::stringstream output;
	OUT::outDynasties(output, {EU5::Dynasty{"ck3_dynasty_7", "ck3_dynasty_7_name", "stockholm", 7}});

	EXPECT_THAT(output.str(), testing::HasSubstr("include = \"setup/1337/04_dynasties\"\n"));
	EXPECT_THAT(output.str(), testing::HasSubstr("\tck3_dynasty_7 = {\n\t\tname = { name = ck3_dynasty_7_name }\n\t\thome = stockholm\n\t}\n"));
}

TEST(Output_CharactersTests, eu5sOwnDynastiesAreNotDefinedAgain)
{
	EU5::Dynasty habsburg{"habsburg_dynasty", "", "", 12};
	habsburg.vanilla = true;
	std::stringstream output;
	OUT::outDynasties(output, {habsburg, EU5::Dynasty{"ck3_house_7", "ck3_house_7", "stockholm", 7}});

	EXPECT_THAT(output.str(), testing::Not(testing::HasSubstr("habsburg_dynasty")));
	EXPECT_THAT(output.str(), testing::HasSubstr("\tck3_house_7 = {\n"));
}
