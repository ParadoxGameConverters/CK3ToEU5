#include "CommonFunctions.h"
#include "DiscoveryManager/DiscoveryManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
std::map<std::string, EU5::VanillaCountry> prepareVanillaCountries()
{
	std::map<std::string, EU5::VanillaCountry> countries;

	std::stringstream sweden;
	sweden << "own_control_core = { stockholm uppsala }\n";
	sweden << "include = \"catholic_monarchy\"\n"; // not about discovery at all
	sweden << "include = \"expl_scandinavia\"\n";
	sweden << "discovered_areas = { labrador_sea_area }\n";
	countries.emplace("SWE", EU5::VanillaCountry(sweden));

	std::stringstream novgorod;
	novgorod << "own_control_core = { novgorod }\n";
	novgorod << "include = \"expl_novgorod\"\n";
	countries.emplace("NOV", EU5::VanillaCountry(novgorod));

	std::stringstream ignorant;
	ignorant << "own_control_core = { nowhere }\n";
	countries.emplace("IGN", EU5::VanillaCountry(ignorant));

	return countries;
}

EU5::RegionManager prepareRegions()
{
	EU5::RegionManager regionManager;
	std::stringstream input;
	input << "europe = { western_europe = { scandinavian_region = { svealand_area = { uppland_province = { stockholm uppsala } } } } ";
	input << "eastern_europe = { russian_region = { novgorod_area = { novgorod_province = { novgorod } } } } }\n";
	regionManager.loadRegions(input);
	return regionManager;
}
} // namespace

TEST(EU5World_DiscoveryManagerTests, vanillaCountriesKnowTheirTemplatesAndLists)
{
	const auto countries = prepareVanillaCountries();

	EXPECT_THAT(countries.at("SWE").getDiscovery().templates, testing::ElementsAre("expl_scandinavia"));
	EXPECT_THAT(countries.at("SWE").getDiscovery().lists.at("discovered_areas"), testing::ElementsAre("labrador_sea_area"));
	EXPECT_TRUE(countries.at("IGN").getDiscovery().empty());

	// We only read them, they still go out with the rest, verbatim: both includes and the list. Locations are kept apart.
	EXPECT_EQ(3, countries.at("SWE").getItems().size());
}

TEST(EU5World_DiscoveryManagerTests, CK3RealmLearnsFromWhoeverHeldItsCapital)
{
	EU5::DiscoveryManager discoveryManager;
	discoveryManager.loadVanillaDiscovery(prepareVanillaCountries());

	const auto& discovery = discoveryManager.getDiscovery({"stockholm", "novgorod"}, "stockholm", Configuration::DISCOVEREDBY::Vanilla);

	EXPECT_THAT(discovery.templates, testing::ElementsAre("expl_scandinavia"));
	EXPECT_THAT(discovery.lists.at("discovered_areas"), testing::ElementsAre("labrador_sea_area"));
}

TEST(EU5World_DiscoveryManagerTests, withoutAKnowingCapitalAllFormerOwnersAreAsked)
{
	EU5::DiscoveryManager discoveryManager;
	discoveryManager.loadVanillaDiscovery(prepareVanillaCountries());

	// The capital's vanilla owner knew nothing, so the realm knows what Sweden and Novgorod knew, together.
	const auto& discovery = discoveryManager.getDiscovery({"uppsala", "novgorod", "nowhere"}, "nowhere", Configuration::DISCOVEREDBY::Vanilla);

	EXPECT_THAT(discovery.templates, testing::ElementsAre("expl_novgorod", "expl_scandinavia"));
}

TEST(EU5World_DiscoveryManagerTests, landsNobodyHeldTeachNothing)
{
	EU5::DiscoveryManager discoveryManager;
	discoveryManager.loadVanillaDiscovery(prepareVanillaCountries());

	EXPECT_TRUE(discoveryManager.getDiscovery({"atlantis"}, "atlantis", Configuration::DISCOVEREDBY::Vanilla).empty());
}

TEST(EU5World_DiscoveryManagerTests, dynamicDiscoveryAddsAllOfCK3sMap)
{
	EU5::DiscoveryManager discoveryManager;
	discoveryManager.loadVanillaDiscovery(prepareVanillaCountries());
	discoveryManager.loadCK3Map({"stockholm", "novgorod", "atlantis"}, prepareRegions()); // atlantis is not on EU5's map

	const auto& discovery = discoveryManager.getDiscovery({"stockholm"}, "stockholm", Configuration::DISCOVEREDBY::Dynamic);

	EXPECT_THAT(discoveryManager.getCK3Regions(), testing::ElementsAre("russian_region", "scandinavian_region"));
	EXPECT_THAT(discovery.templates, testing::ElementsAre("expl_scandinavia"));
	EXPECT_THAT(discovery.lists.at("discovered_regions"), testing::ElementsAre("russian_region", "scandinavian_region"));
	EXPECT_THAT(discovery.lists.at("discovered_areas"), testing::ElementsAre("labrador_sea_area", "svealand_area"));
}

TEST(EU5World_DiscoveryManagerTests, aRealmKnowsItsOwnLandsWhateverItsPredecessorsKnew)
{
	EU5::DiscoveryManager discoveryManager;
	discoveryManager.loadVanillaDiscovery(prepareVanillaCountries());
	discoveryManager.loadCK3Map({"stockholm", "novgorod", "nowhere"}, prepareRegions());

	// Sweden held the capital and knew of Scandinavia and Labrador, not of Novgorod.
	const auto& discovery = discoveryManager.getDiscovery({"stockholm", "novgorod"}, "stockholm", Configuration::DISCOVEREDBY::Vanilla);
	EXPECT_THAT(discovery.lists.at("discovered_areas"), testing::ElementsAre("labrador_sea_area", "novgorod_area", "svealand_area"));

	// Lands EU5's map has no area for teach nothing.
	EXPECT_TRUE(discoveryManager.getDiscovery({"nowhere"}, "nowhere", Configuration::DISCOVEREDBY::Vanilla).empty());
}

TEST(EU5World_DiscoveryManagerTests, vanillaDiscoveryIgnoresCK3sMap)
{
	EU5::DiscoveryManager discoveryManager;
	discoveryManager.loadVanillaDiscovery(prepareVanillaCountries());
	discoveryManager.loadCK3Map({"stockholm", "novgorod"}, prepareRegions());

	const auto& discovery = discoveryManager.getDiscovery({"stockholm"}, "stockholm", Configuration::DISCOVEREDBY::Vanilla);

	EXPECT_FALSE(discovery.lists.contains("discovered_regions"));
}
