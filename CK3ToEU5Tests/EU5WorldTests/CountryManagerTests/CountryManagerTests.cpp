#include "CharacterManager/CK3Character.h"
#include "Color.h"
#include "CountryManager/CountryManager.h"
#include "DynastyManager/CK3Dynasty.h"
#include "DynastyManager/CK3House.h"
#include "LandedTitlesLoader/LandedTitle.h"
#include "TitleManager/Title.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(EU5World_CountryManagerTests, capitalStaysWhereTheRealmWantedIt)
{
	EXPECT_EQ("paris", EU5::CountryManager::pickCapital("paris", {"orleans", "paris"}));
}

TEST(EU5World_CountryManagerTests, aLostCapitalMovesToWhatTheRealmOwns)
{
	EXPECT_EQ("orleans", EU5::CountryManager::pickCapital("paris", {"orleans", "tours"}));
	EXPECT_EQ("orleans", EU5::CountryManager::pickCapital("", {"orleans", "tours"}));
}

TEST(EU5World_CountryManagerTests, noLandNoCapital)
{
	EXPECT_TRUE(EU5::CountryManager::pickCapital("paris", {}).empty());
}

TEST(EU5World_CountryManagerTests, genderLawDecidesTheHeirSelection)
{
	std::stringstream input;
	input << "link = { eu5 = salic_law ck3 = single_heir_succession_law gender = male_only_law }\n";
	input << "link = { eu5 = cognatic_primogeniture ck3 = single_heir_succession_law }\n";
	input << "link = { eu5 = partition_inheritance ck3 = partition_succession_law }\n";
	mappers::SuccessionMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("salic_law", EU5::CountryManager::pickHeirSelection({"male_only_law", "single_heir_succession_law", "crown_authority_2"}, mapper));
	EXPECT_EQ("cognatic_primogeniture", EU5::CountryManager::pickHeirSelection({"equal_law", "single_heir_succession_law"}, mapper));
	EXPECT_EQ("partition_inheritance", EU5::CountryManager::pickHeirSelection({"male_preference_law", "partition_succession_law"}, mapper));
	EXPECT_FALSE(EU5::CountryManager::pickHeirSelection({"crown_authority_2"}, mapper));
}

namespace
{
EU5::RegionManager prepareIberia()
{
	EU5::RegionManager regionManager;
	std::stringstream input;
	input << "europe = { western_europe = { iberia_region = { castille_area = { toledo_province = { toledo madrid } } ";
	input << "portugal_area = { lisboa_province = { lisboa } } } } }\n";
	regionManager.loadRegions(input);
	return regionManager;
}

EU5::DefaultMapParser preparePorts()
{
	EU5::DefaultMapParser parser;
	std::stringstream input;
	input << "LandProvince;SeaZone;x;y;\n";
	input << "lisboa;tagus_estuary;1;2;x\n";
	parser.loadPorts(input);
	return parser;
}

EU5::Country prepareKingdom(const std::set<std::string>& locations, const std::string& capital, const std::string& religion)
{
	EU5::Country country("CAS");
	country.setLocations(locations);
	country.getDetails().governmentType = "monarchy";
	country.getDetails().capital = capital;
	country.getDetails().religion = religion;
	return country;
}
} // namespace

TEST(EU5World_CountryManagerTests, theTemplateProfileTellsGovernmentReligionWhereaboutsAndCoast)
{
	const auto country = prepareKingdom({"toledo", "lisboa"}, "toledo", "catholic");

	const auto& profile = EU5::CountryManager::getTemplateProfile(country, {{"catholic", "christian"}}, prepareIberia(), preparePorts());

	EXPECT_EQ("monarchy", profile.government);
	EXPECT_EQ("catholic", profile.religion);
	EXPECT_EQ("christian", profile.religionGroup);
	EXPECT_THAT(profile.geography, testing::UnorderedElementsAre("toledo", "toledo_province", "castille_area", "iberia_region", "western_europe", "europe"));
	EXPECT_TRUE(profile.coastal); // Lisboa has a port, though the capital doesn't.
}

TEST(EU5World_CountryManagerTests, aRealmWithoutPortsIsLandlockedAndAnUnknownReligionHasNoGroup)
{
	const auto country = prepareKingdom({"toledo", "madrid"}, "toledo", "ck3_mystery_faith");

	const auto& profile = EU5::CountryManager::getTemplateProfile(country, {{"catholic", "christian"}}, prepareIberia(), preparePorts());

	EXPECT_FALSE(profile.coastal);
	EXPECT_TRUE(profile.religionGroup.empty());
}

TEST(EU5World_CountryManagerTests, aCatholicKingdomInIberiaTakesTheIberianTemplateForItsCoast)
{
	std::stringstream rules;
	rules << "link = { template = iberian_monarchy religion = catholic geography = iberia_region coastal = yes }\n";
	rules << "link = { template = iberian_monarchy_no_coast religion = catholic geography = iberia_region }\n";
	mappers::CountryTemplateMapper templateMapper;
	templateMapper.loadMappingRules(rules);
	const std::map<std::string, std::string> religionGroups{{"catholic", "christian"}};
	const auto regions = prepareIberia();
	const auto ports = preparePorts();

	const auto portugal = prepareKingdom({"lisboa"}, "lisboa", "catholic");
	const auto castile = prepareKingdom({"toledo", "madrid"}, "toledo", "catholic");

	EXPECT_EQ("iberian_monarchy", templateMapper.getTemplate(EU5::CountryManager::getTemplateProfile(portugal, religionGroups, regions, ports)));
	EXPECT_EQ("iberian_monarchy_no_coast", templateMapper.getTemplate(EU5::CountryManager::getTemplateProfile(castile, religionGroups, regions, ports)));
}

TEST(EU5World_CountryManagerTests, aCountryFollowsTheSchoolOfItsCapitalOrOfMostOfItsFaith)
{
	// Vanilla's Granada is Maliki in Granada; Ottoman land is Hanafi, more of it than Granada's; Delhi is Hindu.
	const std::map<std::string, std::pair<std::string, std::string>> vanillaSchools{{"granada", {"sunni", "maliki_school"}},
		 {"bursa", {"sunni", "hanafi_school"}},
		 {"iznik", {"sunni", "hanafi_school"}},
		 {"delhi", {"hindu", "yoga_school"}}};

	EXPECT_EQ("maliki_school", EU5::CountryManager::pickReligiousSchool("sunni", "granada", vanillaSchools));
	EXPECT_EQ("hanafi_school", EU5::CountryManager::pickReligiousSchool("sunni", "toledo", vanillaSchools)); // nobody's there
	EXPECT_EQ("hanafi_school", EU5::CountryManager::pickReligiousSchool("sunni", "delhi", vanillaSchools));	// not a Sunni there
	EXPECT_FALSE(EU5::CountryManager::pickReligiousSchool("catholic", "granada", vanillaSchools));
}

TEST(EU5World_CountryManagerTests, onlyANotableTreasuryIsKeptScaledToVanillas)
{
	EXPECT_FALSE(EU5::CountryManager::pickStartingGold(0.0));
	EXPECT_FALSE(EU5::CountryManager::pickStartingGold(300.0));	 // 60: EU5's default is as good
	EXPECT_FALSE(EU5::CountryManager::pickStartingGold(-300.0)); // and so for small debts
	EXPECT_EQ(100, EU5::CountryManager::pickStartingGold(500.0));
	EXPECT_EQ(500, EU5::CountryManager::pickStartingGold(2512.0));	  // Venice
	EXPECT_EQ(-300, EU5::CountryManager::pickStartingGold(-1500.0)); // Byzantium
}

TEST(EU5World_CountryManagerTests, aTreasuryStaysWithinVanillasRange)
{
	EXPECT_EQ(2500, EU5::CountryManager::pickStartingGold(100000.0)); // Mansa Musa is the richest EU5 knows.
	EXPECT_EQ(-500, EU5::CountryManager::pickStartingGold(-20000.0)); // Denmark the poorest.
}

TEST(EU5World_CountryManagerTests, crownAuthorityMovesTheTemplatesCentralization)
{
	EXPECT_EQ(60, EU5::CountryManager::pickCentralization({"crown_authority_0"}, 40)); // vassals do as they please
	EXPECT_EQ(40, EU5::CountryManager::pickCentralization({"crown_authority_1"}, 40)); // what the template describes
	EXPECT_EQ(20, EU5::CountryManager::pickCentralization({"crown_authority_2"}, 40));
	EXPECT_EQ(0, EU5::CountryManager::pickCentralization({"crown_authority_3", "male_only_law"}, 40));
	EXPECT_EQ(60, EU5::CountryManager::pickCentralization({"tribal_authority_1"}, 60));
	EXPECT_EQ(20, EU5::CountryManager::pickCentralization({"tribal_authority_3"}, 60));
}

TEST(EU5World_CountryManagerTests, centralizationStaysWithinBoundsAndNeedsAnAuthorityLaw)
{
	EXPECT_EQ(-100, EU5::CountryManager::pickCentralization({"crown_authority_3"}, -75));
	EXPECT_EQ(100, EU5::CountryManager::pickCentralization({"tribal_authority_0"}, 100));
	EXPECT_EQ(-20, EU5::CountryManager::pickCentralization({"crown_authority_2"}, std::nullopt)); // around EU5's own 0
	EXPECT_FALSE(EU5::CountryManager::pickCentralization({"male_only_law"}, 40));
}

TEST(EU5World_CountryManagerTests, monogamousFaithsMarryOneWife)
{
	EXPECT_EQ("monogamous_marriage",
		 EU5::CountryManager::pickMarriageLaw({"tenet_esotericism", "doctrine_monogamy"}, "monarchy", "norse_pagan_religion", "folk_european_group", "polygyny"));
	EXPECT_EQ("monogamous_marriage", EU5::CountryManager::pickMarriageLaw({"doctrine_monogamy"}, "monarchy", "sunni", "muslim", "muslim_marriage"));
	EXPECT_FALSE(EU5::CountryManager::pickMarriageLaw({"doctrine_monogamy"}, "monarchy", "catholic", "christian", "monogamous_marriage"));
}

TEST(EU5World_CountryManagerTests, polygamousFaithsMarryMoreWhereEU5LetsThem)
{
	EXPECT_EQ("muslim_marriage", EU5::CountryManager::pickMarriageLaw({"doctrine_polygamy"}, "monarchy", "sunni", "muslim", "monogamous_marriage"));
	EXPECT_EQ("polygyny",
		 EU5::CountryManager::pickMarriageLaw({"doctrine_concubines"}, "tribe", "slavic_religion", "folk_european_group", "monogamous_marriage"));
	EXPECT_EQ("polygyny", EU5::CountryManager::pickMarriageLaw({"doctrine_polygamy"}, "monarchy", "hindu", "dharmic", std::nullopt));
	// A Christian with concubines gets nothing EU5 doesn't have.
	EXPECT_FALSE(EU5::CountryManager::pickMarriageLaw({"doctrine_concubines"}, "monarchy", "catholic", "christian", "monogamous_marriage"));
	// A template that already allows more wives knows the local flavor.
	EXPECT_FALSE(EU5::CountryManager::pickMarriageLaw({"doctrine_concubines"}, "monarchy", "mahayana", "buddhist", "dishu_system"));
}

TEST(EU5World_CountryManagerTests, theocraciesAndFaithsWithoutAMarriageDoctrineKeepTheTemplatesLaw)
{
	EXPECT_FALSE(EU5::CountryManager::pickMarriageLaw({"doctrine_polygamy"}, "theocracy", "sunni", "muslim", "celibacy"));
	EXPECT_FALSE(EU5::CountryManager::pickMarriageLaw({"tenet_esotericism"}, "monarchy", "sunni", "muslim", "monogamous_marriage"));
	EXPECT_FALSE(EU5::CountryManager::pickMarriageLaw({}, "monarchy", "", "", std::nullopt));
}

TEST(EU5World_CountryManagerTests, theHeirReligionLawFitsTheHeirSelection)
{
	std::stringstream input;
	input << "theocratic_elective = { custom_tags = { empty_heir_religion_law } }\n";
	input << "salic_law = { }\n";
	EU5::HeirSelectionLoader heirSelectionLoader;
	heirSelectionLoader.loadHeirSelections(input);

	// A Hindu theocracy on a monarchy's template elects from the clergy.
	EXPECT_EQ("heir_special_succession", EU5::CountryManager::pickHeirReligionLaw("theocratic_elective", heirSelectionLoader, "heir_same_religion"));
	EXPECT_FALSE(EU5::CountryManager::pickHeirReligionLaw("theocratic_elective", heirSelectionLoader, "heir_special_succession"));
	// A bishopric's template on a hereditary monarchy has an heir after all.
	EXPECT_EQ("heir_same_religion", EU5::CountryManager::pickHeirReligionLaw("salic_law", heirSelectionLoader, "heir_special_succession"));
	EXPECT_FALSE(EU5::CountryManager::pickHeirReligionLaw("salic_law", heirSelectionLoader, "heir_any_religion"));
	// No heir selection of ours, the template's own goes with its own law.
	EXPECT_FALSE(EU5::CountryManager::pickHeirReligionLaw("", heirSelectionLoader, "heir_special_succession"));
}

TEST(EU5World_CountryManagerTests, aMuslimRealmNamedAfterItsDynastyGoesByItsOwnName)
{
	// EU5 calls it Almoravid Sultanate of Maghreb itself; with CK3's name it'd be Almoravid Sultanate of Almoravid.
	CK3::Title maghreb;
	maghreb.setLocalizedNames({{"english", "Almoravid"}});
	maghreb.setLocalizedAdjectives({{"english", "Almoravid"}});
	maghreb.setLocalizedOwnNames({{"english", "Maghreb"}});
	maghreb.setLocalizedOwnAdjectives({{"english", "Maghrebi"}});

	const auto& [muslimNames, muslimAdjectives] = EU5::CountryManager::pickNames(maghreb, "muslim");
	EXPECT_THAT(muslimNames, testing::ElementsAre(testing::Pair("english", "Maghreb")));
	EXPECT_THAT(muslimAdjectives, testing::ElementsAre(testing::Pair("english", "Maghrebi")));

	// Nobody else hears of the dynasty, so it stays in the name.
	const auto& [christianNames, christianAdjectives] = EU5::CountryManager::pickNames(maghreb, "christian");
	EXPECT_THAT(christianNames, testing::ElementsAre(testing::Pair("english", "Almoravid")));
	EXPECT_THAT(christianAdjectives, testing::ElementsAre(testing::Pair("english", "Almoravid")));
}

TEST(EU5World_CountryManagerTests, aMuslimRealmNotNamedAfterADynastyKeepsItsName)
{
	CK3::Title granada;
	granada.setLocalizedNames({{"english", "Granada"}});

	EXPECT_THAT(EU5::CountryManager::pickNames(granada, "muslim").first, testing::ElementsAre(testing::Pair("english", "Granada")));
}
