#include "CommonFunctions.h"
#include "DevelopmentManager/DevelopmentManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
EU5::RegionManager prepareRegions()
{
	EU5::RegionManager regionManager;
	std::stringstream input;
	input << "europe = { western_europe = { scandinavian_region = { svealand_area = { uppland_province = { stockholm norrtalje uppsala } } } } }\n";
	regionManager.loadRegions(input);
	return regionManager;
}

EU5::VanillaBlock prepareFormula()
{
	std::stringstream input;
	input << "base = -2\n";
	input << "coastal = 5 # multiplies by natural harbor suitability\n";
	input << "scandinavian_region = 10\n";
	input << "svealand_area = 4\n";
	input << "uppland_province = 1.5\n";
	input << "stockholm = 3\n";
	return EU5::VanillaBlock(input);
}
} // namespace

TEST(EU5World_DevelopmentManagerTests, vanillaFormulaIsKeptAsItWas)
{
	EU5::DevelopmentManager developmentManager;
	developmentManager.loadVanillaFormula(prepareFormula());

	EXPECT_TRUE(developmentManager.isVanilla());
	EXPECT_THAT(developmentManager.getFormula(),
		 testing::ElementsAre(std::pair<std::string, std::string>{"base", "-2"},
			  std::pair<std::string, std::string>{"coastal", "5"},
			  std::pair<std::string, std::string>{"scandinavian_region", "10"},
			  std::pair<std::string, std::string>{"svealand_area", "4"},
			  std::pair<std::string, std::string>{"uppland_province", "1.5"},
			  std::pair<std::string, std::string>{"stockholm", "3"}));
}

TEST(EU5World_DevelopmentManagerTests, geographicDevelopmentAddsRegionAreaProvinceAndLocation)
{
	const auto regionManager = prepareRegions();
	EU5::DevelopmentManager developmentManager;
	developmentManager.loadVanillaFormula(prepareFormula());

	EXPECT_DOUBLE_EQ(18.5, developmentManager.getGeographicDevelopment("stockholm", regionManager)); // 10 + 4 + 1.5 + 3
	EXPECT_DOUBLE_EQ(15.5, developmentManager.getGeographicDevelopment("uppsala", regionManager));	 // no term of its own
	EXPECT_DOUBLE_EQ(0.0, developmentManager.getGeographicDevelopment("atlantis", regionManager));	 // nowhere at all
}

TEST(EU5World_DevelopmentManagerTests, locationsArePinnedToWhatWeWantThem)
{
	const auto regionManager = prepareRegions();
	EU5::DevelopmentManager developmentManager;
	developmentManager.loadVanillaFormula(prepareFormula());

	developmentManager.setGeographicDevelopment("stockholm", 25.0, regionManager);
	developmentManager.setGeographicDevelopment("uppsala", 8.25, regionManager);

	EXPECT_FALSE(developmentManager.isVanilla());
	EXPECT_DOUBLE_EQ(25.0, developmentManager.getGeographicDevelopment("stockholm", regionManager));
	EXPECT_DOUBLE_EQ(8.25, developmentManager.getGeographicDevelopment("uppsala", regionManager));
	EXPECT_DOUBLE_EQ(15.5, developmentManager.getGeographicDevelopment("norrtalje", regionManager)); // untouched

	// Vanilla's stockholm = 3 is gone, ours replaces it. Region, area and province stay for the places CK3 did not know.
	EXPECT_THAT(developmentManager.getFormula(),
		 testing::ElementsAre(std::pair<std::string, std::string>{"base", "-2"},
			  std::pair<std::string, std::string>{"coastal", "5"},
			  std::pair<std::string, std::string>{"scandinavian_region", "10"},
			  std::pair<std::string, std::string>{"svealand_area", "4"},
			  std::pair<std::string, std::string>{"uppland_province", "1.5"},
			  std::pair<std::string, std::string>{"stockholm", "9.5"},
			  std::pair<std::string, std::string>{"uppsala", "-7.25"}));
}

TEST(EU5World_DevelopmentManagerTests, locationsOffTheMapAreNotPinned)
{
	const auto regionManager = prepareRegions();
	EU5::DevelopmentManager developmentManager;
	developmentManager.loadVanillaFormula(prepareFormula());

	std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	developmentManager.setGeographicDevelopment("atlantis", 25.0, regionManager);
	std::cout.rdbuf(stdOutBuf);

	EXPECT_TRUE(developmentManager.isVanilla());
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Cannot set development for atlantis, it is not on EU5's map."));
}

TEST(EU5World_DevelopmentManagerTests, brokenTermsAreDropped)
{
	std::stringstream input;
	input << "base = -2\n";
	input << "broken = { 1 2 }\n";
	input << "nonsense = lots\n";
	EU5::DevelopmentManager developmentManager;

	std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	developmentManager.loadVanillaFormula(EU5::VanillaBlock(input));
	std::cout.rdbuf(stdOutBuf);

	EXPECT_THAT(developmentManager.getFormula(), testing::ElementsAre(std::pair<std::string, std::string>{"base", "-2"}));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Development term broken is not a simple value. Dropping it."));
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] Development term nonsense = lots is not a number. Dropping it."));
}
