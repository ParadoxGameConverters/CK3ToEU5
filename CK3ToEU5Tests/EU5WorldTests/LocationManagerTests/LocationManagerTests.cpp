#include "BuildingMapper/BuildingMapper.h"
#include "LocationManager/LocationManager.h"
#include "ProvinceManager/CK3Province.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(EU5World_LocationManagerTests, mostBaroniesTakeTheLocation)
{
	EXPECT_EQ("FRA", EU5::LocationManager::pickWinner({{"ENG", 1}, {"FRA", 3}, {"BUR", 2}}));
}

TEST(EU5World_LocationManagerTests, aTieGoesToTheFirstTagSoEveryRunAgrees)
{
	EXPECT_EQ("BUR", EU5::LocationManager::pickWinner({{"FRA", 2}, {"BUR", 2}}));
}

TEST(EU5World_LocationManagerTests, noVotesNoWinner)
{
	EXPECT_FALSE(EU5::LocationManager::pickWinner({}));
	EXPECT_FALSE(EU5::LocationManager::pickWinner({{"FRA", 0}}));
}

TEST(EU5World_LocationManagerTests, vanillaPeopleTakeCK3sCultureAndFaith)
{
	std::stringstream input;
	input << "define_pop = { type = burghers size = 0.910 culture = swedish religion = catholic }\n";
	input << "define_pop = { type = burghers size = 0.740 culture = holsatian religion = catholic }\n";
	input << "define_pop = { type = peasants size = 18.5 culture = swedish religion = catholic }\n";
	const EU5::VanillaBlock vanillaPops(input);

	const auto& pops = EU5::LocationManager::convertPops(vanillaPops, "norse", "norse_pagan");

	ASSERT_EQ(2, pops.size());
	EXPECT_EQ("burghers", pops[0].type);
	EXPECT_NEAR(1.65, pops[0].size, 0.0001); // two cultures of burghers are one now
	EXPECT_EQ("norse", pops[0].culture);
	EXPECT_EQ("norse_pagan", pops[0].religion);
	EXPECT_EQ("peasants", pops[1].type);
	EXPECT_NEAR(18.5, pops[1].size, 0.0001);
}

TEST(EU5World_LocationManagerTests, unmappedCultureKeepsVanillasPeople)
{
	std::stringstream input;
	input << "define_pop = { type = burghers size = 0.9 culture = swedish religion = catholic }\n";
	input << "define_pop = { type = burghers size = 0.7 culture = holsatian religion = catholic }\n";
	const EU5::VanillaBlock vanillaPops(input);

	const auto& pops = EU5::LocationManager::convertPops(vanillaPops, "", "norse_pagan");

	ASSERT_EQ(2, pops.size());
	EXPECT_EQ("swedish", pops[0].culture);
	EXPECT_EQ("holsatian", pops[1].culture);
	EXPECT_EQ("norse_pagan", pops[1].religion);
}

TEST(EU5World_LocationManagerTests, brokenPopsAreSkipped)
{
	std::stringstream input;
	input << "define_pop = { type = burghers size = lots culture = swedish religion = catholic }\n";
	input << "define_pop = { size = 1 culture = swedish religion = catholic }\n";
	input << "define_pop = { type = nobles size = 0 culture = swedish religion = catholic }\n";
	input << "define_pop = { type = clergy size = 0.1 culture = swedish religion = catholic }\n";
	const EU5::VanillaBlock vanillaPops(input);

	const auto& pops = EU5::LocationManager::convertPops(vanillaPops, "", "");

	ASSERT_EQ(1, pops.size());
	EXPECT_EQ("clergy", pops[0].type);
}

TEST(EU5World_LocationManagerTests, townsGoToTheBestBuiltAsFarAsVanillasQuotaGoes)
{
	const std::vector<EU5::TownCandidate> candidates{
		 {"paris", 2, 40, true},
		 {"rouen", 2, 35, false},
		 {"orleans", 1, 20, false},
		 {"tours", 1, 25, false},
		 {"blois", 1, 10, false},
		 {"village", 0, 2, false},
	};

	const auto& ranks = EU5::LocationManager::allotRanks(candidates, 1, 2);

	EXPECT_EQ("city", ranks.at("paris"));
	EXPECT_EQ("town", ranks.at("rouen")); // a city past the quota still makes a town
	EXPECT_EQ("town", ranks.at("tours"));
	EXPECT_FALSE(ranks.contains("orleans"));
	EXPECT_FALSE(ranks.contains("blois"));
	EXPECT_FALSE(ranks.contains("village"));
}

TEST(EU5World_LocationManagerTests, capitalsAreTownsWhateverTheQuota)
{
	const std::vector<EU5::TownCandidate> candidates{{"uppsala", 0, 3, true}, {"sigtuna", 1, 12, false}};

	const auto& ranks = EU5::LocationManager::allotRanks(candidates, 0, 0);

	EXPECT_EQ("town", ranks.at("uppsala"));
	EXPECT_FALSE(ranks.contains("sigtuna"));
}

TEST(EU5World_LocationManagerTests, capitalsCountAgainstTheQuotaAndProsperityBreaksTies)
{
	const std::vector<EU5::TownCandidate> candidates{
		 {"uppsala", 0, 3, true},
		 {"sigtuna", 1, 12, false, 20},
		 {"visby", 1, 12, false, 80},
		 {"kalmar", 1, 30, false, 10},
	};

	const auto& ranks = EU5::LocationManager::allotRanks(candidates, 0, 2);

	EXPECT_EQ("town", ranks.at("uppsala")); // the capital takes one of the two
	EXPECT_EQ("town", ranks.at("visby"));	 // the more prosperous before the better built
	EXPECT_FALSE(ranks.contains("sigtuna"));
	EXPECT_FALSE(ranks.contains("kalmar"));
}

TEST(EU5World_LocationManagerTests, onlyTheHighestBuiltBuildingsStay)
{
	const auto& picked = EU5::LocationManager::pickBuildings({{"barracks", 2}, {"marketplace", 5}, {"temple", 3}, {"castle", 1}}, 2);

	EXPECT_THAT(picked, testing::ElementsAre("marketplace", "temple"));
}

TEST(EU5World_LocationManagerTests, aUniversityOutranksAnyPileOfFarmLevels)
{
	std::stringstream mapInput;
	mapInput << "link = { eu5 = farming_village ck3 = farm_estates }\n";
	mapInput << "link = { eu5 = barracks ck3 = castle_training_grounds }\n";
	mapInput << "link = { eu5 = marketplace ck3 = market_town }\n";
	mapInput << "link = { eu5 = university ck3 = generic_university }\n";
	mappers::BuildingMapper buildingMapper;
	buildingMapper.loadMappingRules(mapInput);

	const auto province = std::make_shared<CK3::Province>();
	province->addBuilding("farm_estates_8");
	province->addBuilding("castle_training_grounds_6");
	province->addBuilding("market_town_5");
	province->addBuilding("generic_university");

	const auto& built = EU5::LocationManager::tallyBuildings({province, nullptr}, buildingMapper);

	EXPECT_EQ(8, built.at("farming_village"));
	EXPECT_EQ(6, built.at("barracks"));
	EXPECT_THAT(EU5::LocationManager::pickBuildings(built, 3), testing::ElementsAre("university", "farming_village", "barracks"));
}

TEST(EU5World_LocationManagerTests, deJureLandOthersHoldBecomesCores)
{
	// France is de jure Paris and Rouen; England holds Rouen, France Paris. Calais was never French.
	const std::map<std::string, std::shared_ptr<CK3::Title>> franceDeJure{{"c_paris", nullptr}, {"c_rouen", nullptr}};
	const std::map<std::string, EU5::HeldLocation> held{{"paris", {"c_paris", "FRA"}},
		 {"rouen", {"c_rouen", "ENG"}},
		 {"caen", {"c_rouen", "NRM"}},
		 {"calais", {"c_calais", "ENG"}}};

	EXPECT_THAT(EU5::LocationManager::pickDeJureCores("FRA", franceDeJure, held), testing::UnorderedElementsAre("rouen", "caen"));
	EXPECT_TRUE(EU5::LocationManager::pickDeJureCores("ENG", {}, held).empty());
}

TEST(EU5World_LocationManagerTests, anEmptyTownLooksLikeVanillasNearestTownOfItsKind)
{
	EU5::RegionManager regions;
	std::stringstream regionInput;
	regionInput << "europe = { scandinavia = { sweden_region = { svealand_area = { uppland_province = { stockholm uppsala sala } ";
	regionInput << "vastmanland_province = { vasteras arboga } } gotaland_area = { ostergotland_province = { linkoping } } } } }\n";
	regions.loadRegions(regionInput);
	EU5::DefaultMapParser ports;
	std::stringstream portInput;
	portInput << "LandProvince;SeaZone;x;y;\nstockholm;baltic_sea;1;2;x\nvasteras;malaren;1;2;x\n";
	ports.loadPorts(portInput);
	const std::map<std::string, std::pair<std::string, std::string>> vanillaTowns{{"stockholm", {"town", "important_scandinavian_town"}},
		 {"uppsala", {"town", "scandinavian_town"}},
		 {"vasteras", {"town", "baltic_town"}},
		 {"linkoping", {"city", "scandinavian_city"}}};

	// Sala is inland in Uppland: Uppsala's look. Arboga, inland in Vastmanland, has only coastal Vasteras in its province, whose port
	// setup won't do inland: Uppsala's again, from its area.
	EXPECT_EQ("scandinavian_town", EU5::LocationManager::pickTownSetup("sala", "town", vanillaTowns, regions, ports));
	EXPECT_EQ("scandinavian_town", EU5::LocationManager::pickTownSetup("arboga", "town", vanillaTowns, regions, ports));
	// Where vanilla has nothing but ports, an inland town still looks like one rather than nothing.
	const std::map<std::string, std::pair<std::string, std::string>> onlyPorts{{"vasteras", {"town", "baltic_town"}}};
	EXPECT_EQ("baltic_town", EU5::LocationManager::pickTownSetup("arboga", "town", onlyPorts, regions, ports));
	// A city in Uppland: no vanilla city in its province or area, Linkoping is one in its region. Its rank beats being near.
	EXPECT_EQ("scandinavian_city", EU5::LocationManager::pickTownSetup("sala", "city", vanillaTowns, regions, ports));
	EXPECT_FALSE(EU5::LocationManager::pickTownSetup("atlantis", "town", vanillaTowns, regions, ports));
}
