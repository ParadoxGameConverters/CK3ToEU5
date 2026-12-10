#include "VanillaSetupLoader/VanillaSetupLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(EU5World_VanillaSetupLoaderTests, countriesAreReadFromTheDoubleCountriesBlock)
{
	std::stringstream input;
	input << "current_age = age_1_traditions\n";
	input << "countries = {\n";
	input << "\tcountries = {\n";
	input << "\t\tSWE = { own_control_core = { stockholm } capital = stockholm }\n";
	input << "\t\t#CTV = { # Order of Calatrava, commented out in vanilla\n";
	input << "\t\t#}\n";
	input << "\t\tNOR = { own_control_core = { oslo } }\n";
	input << "\t\tBROKEN = none\n";
	input << "\t}\n";
	input << "}\n";
	EU5::VanillaSetupLoader loader;
	loader.loadCountries(input);

	ASSERT_EQ(2, loader.getCountries().size());
	EXPECT_EQ("stockholm", loader.getCountries().at("SWE").getCapital());
	EXPECT_THAT(loader.getCountries().at("NOR").getLocations(), testing::ElementsAre("oslo"));
}

TEST(EU5World_VanillaSetupLoaderTests, charactersKeepTheirFileOrder)
{
	std::stringstream input;
	input << "character_db = {\n";
	input << "\tswe_birger_jarl = { tag = SWE }\n";
	input << "\tswe_valdemar_birgersson = { father = swe_birger_jarl tag = SWE }\n"; // parents first, or EU5 crashes
	input << "\tnor_hakan = { tag = NOR }\n";
	input << "}\n";
	EU5::VanillaSetupLoader loader;
	loader.loadCharacters(input);

	ASSERT_EQ(3, loader.getCharacters().size());
	EXPECT_EQ("swe_birger_jarl", loader.getCharacters()[0].first);
	EXPECT_EQ("swe_valdemar_birgersson", loader.getCharacters()[1].first);
	EXPECT_EQ("swe_birger_jarl", loader.getCharacters()[1].second.getValue("father"));
	EXPECT_EQ("nor_hakan", loader.getCharacters()[2].first);
}

TEST(EU5World_VanillaSetupLoaderTests, popsLocationsAndBuildingsCanBeLoaded)
{
	std::stringstream popInput;
	popInput << "locations={\n";
	popInput << "stockholm = {\n";
	popInput << "\tdefine_pop = {\ttype = nobles\tsize = 0.031\tculture = swedish\treligion = catholic }\n";
	popInput << "}\n";
	popInput << "}\n";
	std::stringstream cityInput;
	cityInput << "locations={\n";
	cityInput << "\tstockholm = { rank = town \t\ttown_setup = important_scandinavian_town }\n";
	cityInput << "}\n";
	cityInput << "building_manager = {\n";
	cityInput << "\tcastle \t\t= { tag = SWE level = 1 location = stockholm }\n";
	cityInput << "}\n";
	EU5::VanillaSetupLoader loader;
	loader.loadPops(popInput);
	loader.loadCitiesAndBuildings(cityInput);

	ASSERT_TRUE(loader.getPops().contains("stockholm"));
	EXPECT_EQ(1, loader.getPops().at("stockholm").getItems().size());
	ASSERT_TRUE(loader.getLocationSetups().contains("stockholm"));
	EXPECT_EQ("town", loader.getLocationSetups().at("stockholm").getValue("rank"));
	ASSERT_EQ(1, loader.getBuildings().size());
	EXPECT_EQ("castle", loader.getBuildings()[0].first);
	EXPECT_EQ("SWE", loader.getBuildings()[0].second.getValue("tag"));
}

TEST(EU5World_VanillaSetupLoaderTests, diplomacyOrganizationsColoniesAndArmiesCanBeLoaded)
{
	std::stringstream diplomacyInput;
	diplomacyInput << "diplomacy_manager = {\n";
	diplomacyInput << "\t#scripted_oneway = { first = ENG second = SBL type = guarantee }\n";
	diplomacyInput << "\tdependency = { first = ENG second = WLS subject_type = dominion start_date = 1283.1.1 }\n";
	diplomacyInput << "}\n";
	std::stringstream organizationInput;
	organizationInput << "international_organization_manager = {\n";
	organizationInput << "\tadd_international_organization = { type = hre members = { UBV HAB } leader = UBV }\n";
	organizationInput << "}\n";
	std::stringstream colonyInput;
	colonyInput << "colony_manager={ vasterbotten_province = { tag = SWE category = exclusive } }\n";
	std::stringstream armyInput;
	armyInput << "unit_manager = { army = { country = VEN location = chioggia } levy = { country = VER area = veneto_area } }\n";
	EU5::VanillaSetupLoader loader;
	loader.loadDiplomacy(diplomacyInput);
	loader.loadInternationalOrganizations(organizationInput);
	loader.loadColonies(colonyInput);
	loader.loadArmies(armyInput);

	ASSERT_EQ(1, loader.getDiplomacy().size());
	EXPECT_EQ("dependency", loader.getDiplomacy()[0].first);
	EXPECT_EQ("WLS", loader.getDiplomacy()[0].second.getValue("second"));
	ASSERT_EQ(1, loader.getInternationalOrganizations().size());
	EXPECT_EQ("hre", loader.getInternationalOrganizations()[0].getValue("type"));
	ASSERT_EQ(1, loader.getColonies().size());
	EXPECT_EQ("vasterbotten_province", loader.getColonies()[0].first);
	ASSERT_EQ(2, loader.getArmies().size());
	EXPECT_EQ("levy", loader.getArmies()[1].first);
}

TEST(EU5World_VanillaSetupLoaderTests, missingSetupFolderWarnsButDoesNotThrow)
{
	const auto modFS = commonItems::ModFilesystem("TestFiles/eu5installation/game", {});
	EU5::VanillaSetupLoader loader;

	std::stringstream log;
	auto* const stdOutBuf = std::cout.rdbuf();
	std::cout.rdbuf(log.rdbuf());
	loader.loadVanillaSetup(modFS, "main_menu/setup/nonexistent");
	std::cout.rdbuf(stdOutBuf);

	EXPECT_TRUE(loader.getCountries().empty());
	EXPECT_THAT(log.str(), testing::HasSubstr("[WARNING] There is no main_menu/setup/nonexistent/10_countries.txt."));
}

TEST(EU5World_VanillaSetupLoaderTests, filterCutsCK3LandsAndEverythingThatBelongedToTheGoneCountries)
{
	EU5::VanillaSetupLoader loader;
	std::stringstream countryInput;
	countryInput << "countries = { countries = {\n";
	countryInput << "\tSWE = { own_control_core = { stockholm } }\n";									  // all of it in CK3's map
	countryInput << "\tAZT = { own_control_core = { tenochtitlan } capital = tenochtitlan }\n"; // none of it
	countryInput << "\tNOR = { own_control_core = { oslo vardo } capital = oslo }\n";			  // some of it
	countryInput << "\tFRA = { own_control_core = { la_reunion } }\n";								  // a CK3 realm takes this tag
	countryInput << "\tMRC = { type = army capital = milan }\n";										  // never had land, stays
	countryInput << "} }\n";
	loader.loadCountries(countryInput);

	std::stringstream characterInput;
	characterInput << "character_db = {\n";
	characterInput << "\tswe_birger = { tag = SWE }\n";
	characterInput << "\tazt_acamapichtli = { tag = AZT spouse = swe_birger }\n"; // an unlikely marriage, cut
	characterInput << "\tnor_hakan = { tag = NOR }\n";
	characterInput << "\tfra_philip = { tag = FRA }\n";
	characterInput << "}\n";
	loader.loadCharacters(characterInput);

	std::stringstream popInput;
	popInput << "locations = { stockholm = { define_pop = { type = peasants size = 1 } } vardo = { define_pop = { type = peasants size = 1 } } }\n";
	loader.loadPops(popInput);

	std::stringstream cityInput;
	cityInput << "building_manager = {\n";
	cityInput << "\tcastle = { tag = NOR level = 1 location = oslo }\n";		// NOR stays, Oslo doesn't
	cityInput << "\tstockade = { tag = NOR level = 1 location = vardo }\n"; // both stay
	cityInput << "}\n";
	loader.loadCitiesAndBuildings(cityInput);

	std::stringstream diplomacyInput;
	diplomacyInput << "diplomacy_manager = {\n";
	diplomacyInput << "\tdependency = { first = NOR second = SWE subject_type = vassal }\n";
	diplomacyInput << "\trival = { first = NOR second = AZT }\n";
	diplomacyInput << "}\n";
	loader.loadDiplomacy(diplomacyInput);

	std::stringstream organizationInput;
	organizationInput << "international_organization_manager = {\n";
	organizationInput << "\tadd_international_organization = { type = hre members = { SWE NOR } leader = SWE }\n";
	organizationInput << "\tadd_international_organization = { type = aztec_league members = { AZT NOR } leader = AZT }\n";
	organizationInput << "}\n";
	loader.loadInternationalOrganizations(organizationInput);

	const auto& keptTags = loader.filterSetup({"stockholm", "oslo"}, {"FRA"});

	EXPECT_THAT(keptTags, testing::UnorderedElementsAre("AZT", "MRC", "NOR"));
	EXPECT_THAT(loader.getCountries().at("NOR").getLocations(), testing::ElementsAre("vardo"));
	EXPECT_EQ("vardo", loader.getCountries().at("NOR").getCapital());

	ASSERT_EQ(2, loader.getCharacters().size());
	EXPECT_EQ("azt_acamapichtli", loader.getCharacters()[0].first);
	EXPECT_FALSE(loader.getCharacters()[0].second.getValue("spouse"));
	EXPECT_EQ("nor_hakan", loader.getCharacters()[1].first);

	EXPECT_FALSE(loader.getPops().contains("stockholm"));
	EXPECT_TRUE(loader.getPops().contains("vardo"));

	ASSERT_EQ(1, loader.getBuildings().size());
	EXPECT_EQ("stockade", loader.getBuildings()[0].first);

	ASSERT_EQ(1, loader.getDiplomacy().size());
	EXPECT_EQ("rival", loader.getDiplomacy()[0].first);

	ASSERT_EQ(1, loader.getInternationalOrganizations().size());
	EXPECT_EQ("aztec_league", loader.getInternationalOrganizations()[0].getValue("type"));
	// The Empire is gone from what we write back, but its laws and authority are still there for ours.
	ASSERT_TRUE(loader.getOrganizationSetup("hre"));
	EXPECT_EQ("SWE", loader.getOrganizationSetup("hre")->getValue("leader"));
	EXPECT_FALSE(loader.getOrganizationSetup("middle_kingdom"));
}

TEST(EU5World_VanillaSetupLoaderTests, rulersFromGoneCountriesStayAndServeWhoeverNeedsThem)
{
	EU5::VanillaSetupLoader loader;
	std::stringstream countryInput;
	countryInput << "countries = { countries = {\n";
	countryInput << "\tSWE = { own_control_core = { stockholm } government = { ruler = swe_magnus } }\n"; // all of it in CK3's map
	countryInput << "\tGRL = { own_control_core = { gardr } government = { ruler = swe_magnus ruler_term = { character = nor_hakan } } }\n";
	countryInput << "} }\n";
	loader.loadCountries(countryInput);

	std::stringstream characterInput;
	characterInput << "character_db = {\n";
	characterInput << "\tswe_erik = { tag = SWE }\n";							 // nobody needs him
	characterInput << "\tswe_magnus = { tag = SWE father = swe_erik }\n"; // Greenland needs him
	characterInput << "\tnor_hakan = { tag = NOR }\n";							 // and his predecessor, from a country that never was
	characterInput << "}\n";
	loader.loadCharacters(characterInput);

	loader.filterSetup({"stockholm"}, {});

	ASSERT_EQ(2, loader.getCharacters().size());
	EXPECT_EQ("swe_magnus", loader.getCharacters()[0].first);
	EXPECT_EQ("GRL", loader.getCharacters()[0].second.getValue("tag"));
	EXPECT_FALSE(loader.getCharacters()[0].second.getValue("father"));
	EXPECT_EQ("nor_hakan", loader.getCharacters()[1].first);
	EXPECT_EQ("GRL", loader.getCharacters()[1].second.getValue("tag"));
}

TEST(EU5World_VanillaSetupLoaderTests, controlledOrClaimedLandDoesNotKeepACountryAlive)
{
	EU5::VanillaSetupLoader loader;
	std::stringstream countryInput;
	countryInput << "countries = { countries = {\n";
	countryInput << "\tKHI = { own_control_core = { khiva } our_cores_conquered_by_others = { merv } capital = khiva }\n";
	countryInput << "\tPOP = { type = pop add_pops_from_locations = { merv } }\n"; // pop countries own through their pops
	countryInput << "} }\n";
	loader.loadCountries(countryInput);

	const auto& keptTags = loader.filterSetup({"khiva"}, {});

	EXPECT_THAT(keptTags, testing::ElementsAre("POP"));
}

TEST(EU5World_VanillaSetupLoaderTests, warsOpinionsRivalsAndPreferencesFollowTheirCountries)
{
	EU5::VanillaSetupLoader loader;
	std::stringstream countryInput;
	countryInput << "countries = { countries = {\n";
	countryInput << "\tSWE = { own_control_core = { stockholm } }\n";
	countryInput << "\tAZT = { own_control_core = { tenochtitlan } }\n";
	countryInput << "\tTLA = { own_control_core = { tlaxcala } }\n";
	countryInput << "} }\n";
	loader.loadCountries(countryInput);

	std::stringstream warInput;
	warInput << "war_manager = {\n";
	warInput << "\twar = { attacker = { country = AZT } defender = { country = TLA } }\n";
	warInput << "\twar = { war_name = { first = { name = \"SWE\" } } attacker = { country = SWE } defender = { country = TLA } }\n";
	warInput << "}\n";
	loader.loadWars(warInput);
	std::stringstream opinionInput;
	opinionInput << "diplomacy_manager = { opinion = { first = AZT second = TLA type = opinion_angry } opinion = { first = SWE second = AZT } }\n";
	loader.loadOpinions(opinionInput);
	std::stringstream rivalInput;
	rivalInput << "diplomacy_manager = { rival = { first = TLA second = AZT } rival = { first = TLA second = SWE } }\n";
	loader.loadRivals(rivalInput);
	std::stringstream preferenceInput;
	preferenceInput << "countries = { countries = { SWE = { area_preferences = { sweden_colonize_finland } } AZT = { area_preferences = { a } } } }\n";
	loader.loadAreaPreferences(preferenceInput);
	std::stringstream personalityInput;
	personalityInput << "countries = { countries = { SWE = { ai_personality = ai_aggressive } TLA = { ai_personality = ai_defensive } } }\n";
	loader.loadAIPersonalities(personalityInput);

	loader.filterSetup({"stockholm"}, {});

	ASSERT_EQ(1, loader.getWars().size());
	EXPECT_EQ("AZT", loader.getWars()[0].second.findValuesDeep({"country"})[0]);
	ASSERT_EQ(1, loader.getOpinions().size());
	EXPECT_EQ("AZT", loader.getOpinions()[0].second.getValue("first"));
	ASSERT_EQ(1, loader.getRivals().size());
	EXPECT_EQ("AZT", loader.getRivals()[0].second.getValue("second"));
	EXPECT_THAT(loader.getAreaPreferences(), testing::ElementsAre(testing::Key("AZT")));
	EXPECT_THAT(loader.getAIPersonalities(), testing::ElementsAre(testing::Key("TLA")));
}

TEST(EU5World_VanillaSetupLoaderTests, artStaysButVanishedArtistsAndSaintsGo)
{
	EU5::VanillaSetupLoader loader;
	std::stringstream countryInput;
	countryInput << "countries = { countries = {\n";
	countryInput << "\tENG = { own_control_core = { london } }\n";
	countryInput << "\tETH = { own_control_core = { lalibela } }\n";
	countryInput << "} }\n";
	loader.loadCountries(countryInput);

	std::stringstream characterInput;
	characterInput << "character_db = { eng_edward = { tag = ENG } eth_lalibela = { tag = ETH } eng_painter = { tag = ENG } }\n";
	loader.loadCharacters(characterInput);

	std::stringstream artInput;
	artInput << "work_of_art_manager = {\n";
	artInput << "\tpainting = { artist = eng_painter location = london key = a_painting }\n";
	artInput << "\tmonument = { location = lalibela key = a_church }\n";
	artInput << "}\n";
	loader.loadArt(artInput);

	std::stringstream religionInput;
	religionInput << "building_manager = { seat_of_cardinal = { tag = ETH location = lalibela } }\n";
	religionInput << "religion_manager = {\n";
	religionInput << "\tcatholic = { timed_modifier = { modifier = \"limited_indulgences_religion\" } saint = { character = eng_edward country = ENG } }\n";
	religionInput << "\tcoptic = { saint = { character = eth_lalibela country = ETH } }\n";
	religionInput << "}\n";
	loader.loadReligiousBuildings(religionInput);

	loader.filterSetup({"london"}, {});

	ASSERT_EQ(2, loader.getArt().size());
	EXPECT_FALSE(loader.getArt()[0].second.getValue("artist")); // the painting stays in London, but whoever painted it is no more
	EXPECT_EQ("london", loader.getArt()[0].second.getValue("location"));

	ASSERT_EQ(1, loader.getReligiousBuildings().size());
	ASSERT_EQ(2, loader.getReligions().size());
	EXPECT_EQ("catholic", loader.getReligions()[0].first);
	EXPECT_TRUE(loader.getReligions()[0].second.hasItem("timed_modifier"));
	EXPECT_FALSE(loader.getReligions()[0].second.hasItem("saint"));
	EXPECT_TRUE(loader.getReligions()[1].second.hasItem("saint"));
}

TEST(EU5World_VanillaSetupLoaderTests, countriesThatLostAllTheirLandStayAsTagsWithAGovernmentButNoRuler)
{
	EU5::VanillaSetupLoader loader;
	std::stringstream countryInput;
	countryInput << "countries = { countries = {\n";
	countryInput << "\tPAP = { own_control_core = { rome } capital = rome include = \"catholic_bishopric\" dynasty = orsini\n";
	countryInput << "\t\tgovernment = { type = theocracy ruler = pap_benedict ruler_term = { character = pap_benedict } heir_selection = elective }\n";
	countryInput << "\t}\n";
	countryInput << "\tNAP = { own_control_core = { naples } }\n";
	countryInput << "\tHSK = { type = building capital = rome }\n";										  // a clan, its home taken
	countryInput << "\tBNK = { type = building capital = tunis }\n";										  // a bank, outside CK3's map
	countryInput << "\tFRA = { own_control_core = { paris } government = { type = monarchy } }\n"; // a CK3 realm takes this tag
	countryInput << "} }\n";
	loader.loadCountries(countryInput);

	const auto& keptTags = loader.filterSetup({"rome", "naples", "paris"}, {"FRA"});

	EXPECT_THAT(keptTags, testing::ElementsAre("BNK"));
	const auto& absent = loader.getAbsentCountries();
	ASSERT_EQ(3, absent.size());
	EXPECT_TRUE(absent.contains("HSK"));
	EXPECT_FALSE(absent.contains("FRA")); // the CK3 realm sets it up

	const auto& pope = absent.at("PAP");
	EXPECT_FALSE(pope.hasLocations());
	EXPECT_TRUE(pope.getCapital().empty());
	EXPECT_TRUE(pope.getRuler().empty());
	std::map<std::string, std::string> items(pope.getItems().begin(), pope.getItems().end());
	EXPECT_EQ("= \"catholic_bishopric\"", items.at("include"));
	EXPECT_FALSE(items.contains("dynasty"));
	EXPECT_FALSE(items.contains("capital"));
	std::stringstream governmentStream(items.at("government"));
	const EU5::VanillaBlock government(governmentStream);
	EXPECT_EQ("theocracy", government.getValue("type"));
	EXPECT_EQ("elective", government.getValue("heir_selection"));
	EXPECT_EQ("random", government.getValue("ruler"));
	EXPECT_FALSE(government.hasItem("ruler_term"));

	// Nothing to go by: a ruler EU5 makes up, and the government its tag definition says.
	std::stringstream napleStream(absent.at("NAP").getItems().front().second);
	EXPECT_EQ("government", absent.at("NAP").getItems().front().first);
	EXPECT_EQ("random", EU5::VanillaBlock(napleStream).getValue("ruler"));
}

TEST(EU5World_VanillaSetupLoaderTests, theRemnantOfACountryCK3TookMostOfGoesToWhoTookTheMost)
{
	const std::map<std::string, std::string> owners{{"a", "CK1"}, {"b", "CK2"}, {"c", "CK2"}};

	EXPECT_EQ("CK2", EU5::VanillaSetupLoader::pickHeir("ETH", {"a", "b", "c", "d"}, owners, false));
	// Half of it isn't most of it. Norway stands on its other half.
	EXPECT_FALSE(EU5::VanillaSetupLoader::pickHeir("NOR", {"a", "d"}, owners, false));
	EXPECT_FALSE(EU5::VanillaSetupLoader::pickHeir("AZT", {"x", "y"}, owners, false));
}

TEST(EU5World_VanillaSetupLoaderTests, aCountryWhoseTagCK3TookLeavesItsRemnantEvenIfCK3TookLittle)
{
	const std::map<std::string, std::string> owners{{"a", "CK1"}};

	EXPECT_EQ("CK1", EU5::VanillaSetupLoader::pickHeir("DLH", {"a", "x", "y"}, owners, true));
	// None of its land in CK3, and still its tag went to a CK3 realm: that realm is its heir.
	EXPECT_EQ("FRA", EU5::VanillaSetupLoader::pickHeir("FRA", {"la_reunion"}, owners, true));
}

TEST(EU5World_VanillaSetupLoaderTests, remnantsAndTheirBuildingsGoToTheHeirAndTheCountryIsGone)
{
	EU5::VanillaSetupLoader loader;
	std::stringstream countryInput;
	countryInput << "countries = { countries = {\n";
	countryInput << "\tETH = { own_control_core = { aksum gondar lalibela } own_conquered = { harar } control = { zeila } capital = gondar }\n";
	countryInput << "\tNOR = { own_control_core = { oslo vardo } capital = oslo }\n";
	countryInput << "\tFRA = { own_control_core = { la_reunion } }\n";
	countryInput << "} }\n";
	loader.loadCountries(countryInput);

	std::stringstream cityInput;
	cityInput << "building_manager = {\n";
	cityInput << "\tcastle = { tag = ETH level = 1 location = harar }\n";	 // the heir's now
	cityInput << "\tstockade = { tag = ETH level = 1 location = gondar }\n"; // CK3 builds its own
	cityInput << "\ttemple = { tag = ADL level = 1 location = harar }\n";	 // someone else's stays theirs
	cityInput << "}\n";
	loader.loadCitiesAndBuildings(cityInput);

	const std::map<std::string, std::string> owners{{"aksum", "ABY"}, {"gondar", "ABY"}, {"lalibela", "ABY"}, {"oslo", "SWE"}};
	const auto& inheritances = loader.inheritRemnants(owners, {"ABY", "SWE", "FRA"}, EU5::RegionManager());

	EXPECT_THAT(inheritances,
		 testing::UnorderedElementsAre(testing::Pair("ABY", testing::UnorderedElementsAre("harar")),
			  testing::Pair("FRA", testing::UnorderedElementsAre("la_reunion"))));

	const auto& keptTags = loader.filterSetup({"aksum", "gondar", "lalibela", "oslo"}, {"ABY", "SWE", "FRA"});
	EXPECT_THAT(keptTags, testing::UnorderedElementsAre("NOR"));
	ASSERT_EQ(1, loader.getAbsentCountries().size());
	EXPECT_TRUE(loader.getAbsentCountries().contains("ETH"));

	ASSERT_EQ(1, loader.getBuildings().size());
	EXPECT_EQ("castle", loader.getBuildings()[0].first);
	EXPECT_EQ("ABY", loader.getBuildings()[0].second.getValue("tag"));
}

TEST(EU5World_VanillaSetupLoaderTests, aRemnantGoesToWhoeverHoldsItsAreaWhenTheHeirDoesNot)
{
	// Vanilla's Yuan holds both banks of the Amur. CK3's map ends at the river, where CK3 has a Shiwei tribe and no Tang.
	EU5::VanillaSetupLoader loader;
	std::stringstream countryInput;
	countryInput << "countries = { countries = {\n";
	countryInput << "\tCHI = { own_control_core = { beijing kaifeng aigun zeya bureya liaoyang shenyang } capital = beijing }\n";
	countryInput << "} }\n";
	loader.loadCountries(countryInput);

	std::stringstream cityInput;
	cityInput << "building_manager = {\n";
	cityInput << "\tfort = { tag = CHI level = 1 location = zeya }\n";
	cityInput << "}\n";
	loader.loadCitiesAndBuildings(cityInput);

	EU5::RegionManager regionManager;
	std::stringstream regionInput;
	regionInput << "asia = { china = { north_china_region = { beiping_area = { beiping_province = { beijing kaifeng } } } ";
	regionInput << "manchuria_region = { middle_amur_area = { amur_province = { aigun } zeya_province = { zeya bureya } } ";
	regionInput << "liaodong_area = { liaodong_province = { liaoyang } } } } }\n";
	regionManager.loadRegions(regionInput);

	// shenyang is in no area anyone knows: it goes to the heir. So does liaoyang, in an area nobody in CK3 holds.
	const std::map<std::string, std::string> owners{{"beijing", "CHI"}, {"kaifeng", "CHI"}, {"aigun", "SHW"}};
	const auto& inheritances = loader.inheritRemnants(owners, {"CHI", "SHW"}, regionManager);

	EXPECT_THAT(inheritances,
		 testing::UnorderedElementsAre(testing::Pair("CHI", testing::UnorderedElementsAre("liaoyang", "shenyang")),
			  testing::Pair("SHW", testing::UnorderedElementsAre("zeya", "bureya"))));
	ASSERT_EQ(1, loader.getBuildings().size());
	EXPECT_EQ("SHW", loader.getBuildings()[0].second.getValue("tag"));
}
