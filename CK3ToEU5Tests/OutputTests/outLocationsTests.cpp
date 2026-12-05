#include "CommonFunctions.h"
#include "outLocations/outLocations.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Output_LocationsTests, popsAreWrittenForVanillaAndOurLocations)
{
	std::stringstream vanillaInput;
	vanillaInput << "define_pop = { type = tribesmen size = 1.5 culture = nahuatl religion = nahua }";
	const std::map<std::string, EU5::VanillaBlock> vanillaPops{{"tenochtitlan", EU5::VanillaBlock(vanillaInput)}};
	const auto paris = std::make_shared<EU5::Location>("paris");
	paris->addPop({"peasants", 18.9, "french", "catholic"});
	paris->addPop({"nobles", 0.25, "french", "catholic"});
	const auto empty = std::make_shared<EU5::Location>("nowhere");
	const std::map<std::string, std::shared_ptr<EU5::Location>> locations{{"paris", paris}, {"nowhere", empty}};

	std::stringstream output;
	OUT::outPops(output, vanillaPops, locations);

	EXPECT_THAT(output.str(), testing::HasSubstr("tenochtitlan = {\n\tdefine_pop = { type = tribesmen size = 1.5 culture = nahuatl religion = nahua }\n}\n"));
	EXPECT_THAT(output.str(),
		 testing::HasSubstr("paris = {\n"
								  "\tdefine_pop = { type = peasants size = 18.900 culture = french religion = catholic }\n"
								  "\tdefine_pop = { type = nobles size = 0.250 culture = french religion = catholic }\n"
								  "}\n"));
	EXPECT_THAT(output.str(), testing::Not(testing::HasSubstr("nowhere")));
}

TEST(Output_LocationsTests, townsAndBuildingsAreWrittenOnlyWhereTheyMakeSense)
{
	const auto paris = std::make_shared<EU5::Location>("paris");
	paris->setRank("city");
	paris->setOwner("FRA");
	paris->addBuilding({"castle", 2});
	const auto village = std::make_shared<EU5::Location>("village");
	village->setRank("rural_settlement");
	const auto unowned = std::make_shared<EU5::Location>("wilds");
	unowned->addBuilding({"castle", 1}); // nobody to build it, nobody to own it
	const std::map<std::string, std::shared_ptr<EU5::Location>> locations{{"paris", paris}, {"village", village}, {"wilds", unowned}};

	std::stringstream output;
	OUT::outCitiesAndBuildings(output, {}, {}, locations);

	EXPECT_THAT(output.str(), testing::HasSubstr("\tparis = { rank = city }\n"));
	EXPECT_THAT(output.str(), testing::HasSubstr("\tcastle = { tag = FRA level = 2 location = paris }\n"));
	EXPECT_THAT(output.str(), testing::Not(testing::HasSubstr("village")));
	EXPECT_THAT(output.str(), testing::Not(testing::HasSubstr("wilds")));
}

TEST(Output_LocationsTests, developmentIsOneFormula)
{
	std::stringstream output;
	OUT::outDevelopment(output, {{"base", "-2"}, {"coastal", "5"}, {"paris", "12.5"}});

	EXPECT_THAT(output.str(), testing::HasSubstr("development = {\n"));
	EXPECT_THAT(output.str(), testing::HasSubstr("\tbase = -2\n\tcoastal = 5\n\tparis = 12.5\n}\n"));
}
