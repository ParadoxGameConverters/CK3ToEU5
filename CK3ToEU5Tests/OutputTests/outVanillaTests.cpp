#include "CommonFunctions.h"
#include "outLocations/outLocations.h"
#include "outVanilla/outVanilla.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Output_VanillaTests, countryBlocksGoUnderTheDoubleCountriesBlock)
{
	std::stringstream input;
	input << "ai_personality = ai_aggressive";
	const std::map<std::string, EU5::VanillaBlock> personalities{{"MNG", EU5::VanillaBlock(input)}};

	std::stringstream output;
	OUT::outVanillaCountryBlocks(output, personalities);

	std::stringstream expected;
	expected << "countries = {\n";
	expected << "\tcountries = {\n";
	expected << "\t\tMNG = {\n\tai_personality = ai_aggressive\n}\n";
	expected << "\t}\n";
	expected << "}\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_VanillaTests, religionFileHasBothSeatsAndReligions)
{
	std::stringstream seatInput;
	seatInput << "tag = ETH location = lalibela";
	std::stringstream religionInput;
	religionInput << "saint = { character = eth_lalibela country = ETH }";
	const std::vector<std::pair<std::string, EU5::VanillaBlock>> seats{{"seat_of_cardinal", EU5::VanillaBlock(seatInput)}};
	const std::vector<std::pair<std::string, EU5::VanillaBlock>> religions{{"coptic", EU5::VanillaBlock(religionInput)}};

	std::stringstream output;
	OUT::outReligion(output, seats, religions);

	EXPECT_THAT(output.str(), testing::HasSubstr("building_manager = {\n\tseat_of_cardinal = {\n\ttag = ETH\n\tlocation = lalibela\n}\n}\n"));
	EXPECT_THAT(output.str(), testing::HasSubstr("religion_manager = {\n\tcoptic = {\n\tsaint = { character = eth_lalibela country = ETH }\n}\n}\n"));
}

TEST(Output_VanillaTests, opinionsAndRivalriesAreWrittenOnALineEach)
{
	std::stringstream output;
	OUT::outOpinion(output, EU5::Opinion{"POR", "CAS", "opinion_angry"});
	OUT::outRivalry(output, EU5::Rivalry{"CAS", "ARA"});

	EXPECT_EQ("\topinion = { first = POR second = CAS type = opinion_angry }\n\trival = { first = CAS second = ARA }\n", output.str());
}

TEST(Output_VanillaTests, aWorkOfArtIsWrittenWhereItIsKept)
{
	std::stringstream output;
	OUT::outWorkOfArt(output, EU5::WorkOfArt{"regalia", "ck3_artifact_1", "toledo", 100, date("1261.1.1")});

	EXPECT_EQ("\tregalia = { location = toledo origin = toledo quality = 100 creation_date = 1261.1.1 key = ck3_artifact_1 }\n", output.str());
}
