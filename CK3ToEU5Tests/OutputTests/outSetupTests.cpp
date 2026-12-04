#include "CommonFunctions.h"
#include "outMetadataFile/outMetadataFile.h"
#include "outSetup/outSetup.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Output_SetupTests, bookmarkPointsAtOurSetupFolder)
{
	std::stringstream output;
	OUT::outBookmark(output, date("1066.9.15"));

	std::stringstream expected;
	expected << commonItems::utf8BOM;
	expected << "bookmark_ck3toeu5 = {\n";
	expected << "\tstart_date = 1066.9.15\n";
	expected << "\tend_date = 1836.12.31\n";
	expected << "\tsetup_folder = \"setup/ck3toeu5\"\n";
	expected << "}\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_SetupTests, scenariosHaveOnlyThePlayersCountry)
{
	std::stringstream output;
	OUT::outScenarios(output, "FRA");

	EXPECT_THAT(output.str(), testing::HasSubstr("FRA_scenario = {\n\tcountry = FRA\n\tflag = FRA\n"));
	EXPECT_THAT(output.str(), testing::HasSubstr("\tbookmark = bookmark_ck3toeu5\n"));
}

TEST(Output_SetupTests, noPlayerMeansNoScenarios)
{
	// An observer save. Vanilla's scenarios still must go, they want vanilla's countries.
	std::stringstream output;
	OUT::outScenarios(output, "");

	EXPECT_EQ(commonItems::utf8BOM, output.str());
}

TEST(Output_SetupTests, passThroughFilesIncludeVanilla)
{
	std::stringstream output;
	OUT::outIncludeFile(output, "09_roads");

	EXPECT_THAT(output.str(), testing::HasSubstr("include = \"setup/1337/09_roads\"\n"));
}

TEST(Output_SetupTests, emptyFilesKeepTheirManager)
{
	std::stringstream wars;
	std::stringstream preferences;
	OUT::outEmptyFile(wars, "16_wars");
	OUT::outEmptyFile(preferences, "25_area_preferences");

	EXPECT_THAT(wars.str(), testing::HasSubstr("war_manager = {\n}\n"));
	EXPECT_THAT(preferences.str(), testing::HasSubstr("countries = {\n\tcountries = {\n\t}\n}\n"));
}

TEST(Output_SetupTests, metadataNamesTheModAndTheGameVersion)
{
	std::stringstream output;
	OUT::outMetadataFile(output, "test");

	EXPECT_THAT(output.str(), testing::HasSubstr("\t\"name\": \"Converted - test\",\n"));
	EXPECT_THAT(output.str(), testing::HasSubstr("\t\"supported_game_version\": \"1.4.*\",\n"));
}
