#include "CK3LocalizationLoader/CK3LocalizationLoader.h"
#include "CharacterManager/CK3CharacterManager.h"
#include "CoatOfArmsManager/CK3CoatOfArmsManager.h"
#include "CountyManager/CountyManager.h"
#include "LandedTitlesLoader/LandedTitlesLoader.h"
#include "ProvinceManager/CK3ProvinceManager.h"
#include "TitleManager/TitleManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

// Linking titles to each other, to people, to clay, provinces and county details. Hand-built, in save format.

namespace
{
struct LinkedTitles
{
	CK3::CharacterManager characters;
	CK3::TitleManager titles;

	LinkedTitles(const std::string& characterData, const std::string& titleData)
	{
		std::stringstream characterInput(characterData);
		characters.loadCharacters(characterInput);
		std::stringstream titleInput("landed_titles={ " + titleData + " }");
		titles.loadTitles(titleInput, commonItems::Color::Factory());
		titles.linkCharacters(characters);
		characters.linkTitles(titles);
		titles.linkTitles();
		titles.linkCapitals();
	}
};
} // namespace

TEST(CK3World_TitleManagerTests, liegesAndVassalsAreLinkedBothWays)
{
	const LinkedTitles world("1={ landed_data={ domain={ 1 } } } 2={ landed_data={ domain={ 2 3 } } }",
		 "1={ key=k_test holder=1 de_jure_vassals={ 2 } capital=3 }"
		 "2={ key=d_test holder=2 de_facto_liege=1 de_jure_liege=1 de_jure_vassals={ 3 } }"
		 "3={ key=c_test holder=2 de_facto_liege=2 de_jure_liege=2 }");
	const auto& kingdom = world.titles.getTitle("k_test");
	const auto& duchy = world.titles.getTitle("d_test");
	const auto& county = world.titles.getTitle("c_test");

	EXPECT_EQ(kingdom, duchy->getDFLiege());
	EXPECT_EQ(kingdom, duchy->getDJLiege());
	EXPECT_EQ(duchy, county->getDFLiege());
	EXPECT_THAT(kingdom->getDFVassals(), testing::ElementsAre(testing::Pair(2, duchy)));
	EXPECT_THAT(kingdom->getDJVassals(), testing::ElementsAre(testing::Pair(2, duchy)));
	EXPECT_EQ(county, kingdom->getCapital());
	// Counties own themselves.
	EXPECT_THAT(county->getOwnedDFCounties(), testing::ElementsAre(testing::Pair("c_test", county)));
	EXPECT_TRUE(duchy->getOwnedDFCounties().empty());
	// Holders.
	EXPECT_EQ(1, kingdom->getHolder()->getID());
	EXPECT_EQ(2, county->getHolder()->getID());
}

TEST(CK3World_TitleManagerTests, pastHoldersAreLinkedAndTheMissingKeepTheirPlace)
{
	// Sancho reigned, then someone pruned from the save, then the title was destroyed, then Alfonso took it up.
	const LinkedTitles world("1={ first_name=\"Sancho\" dead_data={ date=1295.4.25 } } 2={ first_name=\"Alfonso\" }",
		 "1={ key=k_castile holder=2 history={ 1284.4.4=1 1295.4.25=77 1300.1.1={ type=destroyed holder=77 } 1312.9.7={ type=created holder=2 } } }");
	const auto& history = world.titles.getTitle("k_castile")->getHolderHistory();

	ASSERT_EQ(4, history.size());
	EXPECT_EQ(date(1284, 4, 4), history[0].first);
	EXPECT_EQ(1, history[0].second->getID());
	EXPECT_FALSE(history[1].second); // pruned
	EXPECT_FALSE(history[2].second); // destroyed
	EXPECT_EQ(date(1312, 9, 7), history[3].first);
	EXPECT_EQ(2, history[3].second->getID());
}

TEST(CK3World_TitleManagerTests, danglingLiegesAreFixedNotFatal)
{
	const LinkedTitles world("1={ } 2={ }",
		 "1={ key=k_holderless }"
		 "2={ key=d_one holder=1 de_facto_liege=1 }"									  // liege exists but has no holder.
		 "3={ key=d_two holder=1 de_facto_liege=99 }"								  // liege doesn't exist.
		 "4={ key=c_three holder=2 de_facto_liege=2 de_jure_liege=98 }"		  // de jure liege missing: reroute under de facto liege.
		 "5={ key=c_four holder=2 de_jure_liege=97 de_jure_vassals={ 96 } }"); // missing both ways.

	EXPECT_FALSE(world.titles.getTitle("d_one")->getDFLiege());
	EXPECT_FALSE(world.titles.getTitle("d_one")->getDFLiegeID());
	EXPECT_FALSE(world.titles.getTitle("d_two")->getDFLiege());
	EXPECT_EQ("d_one", world.titles.getTitle("c_three")->getDJLiege()->getName());
	EXPECT_FALSE(world.titles.getTitle("c_four")->getDJLiege());
	EXPECT_TRUE(world.titles.getTitle("c_four")->getDJVassals().empty());
}

TEST(CK3World_TitleManagerTests, missingHoldersAreReplacedByLiegesHolderOrBricked)
{
	const LinkedTitles world("1={ landed_data={ domain={ 1 } } }",
		 "1={ key=k_test holder=1 }"
		 "2={ key=d_orphan holder=55 de_facto_liege=1 }" // holder 55 is gone; the king takes over.
		 "3={ key=d_lost holder=56 }");						 // no liege to take over; bricked.

	EXPECT_EQ(1, world.titles.getTitle("d_orphan")->getHolder()->getID());
	EXPECT_FALSE(world.titles.getTitle("d_lost")->getHolder());
	EXPECT_FALSE(world.titles.getTitle("d_lost")->getHolderID());
}

TEST(CK3World_TitleManagerTests, heirsClaimantsAndElectorsAreLinkedIfAlive)
{
	const LinkedTitles world("1={ } 2={ } 3={ }", "1={ key=e_test holder=1 heir={ 2 77 } claim={ 3 78 } succession_election={ electors={ 1 2 79 } } }");
	const auto& empire = world.titles.getTitle("e_test");

	ASSERT_EQ(1, empire->getHeirs().size());
	EXPECT_EQ(2, empire->getHeirs()[0]->getID());
	EXPECT_THAT(empire->getClaimants(), testing::ElementsAre(testing::Pair(3, testing::_)));
	EXPECT_EQ(2, empire->getElectors().size());
}

TEST(CK3World_TitleManagerTests, deFactoVassalsAreMovedUnderTheirDeJureTitleIfSameHolder)
{
	// The king holds d_test and c_extra. The save puts c_extra directly under the kingdom; it belongs under d_test.
	const LinkedTitles world("1={ landed_data={ domain={ 1 2 3 } } }",
		 "1={ key=k_test holder=1 }"
		 "2={ key=d_test holder=1 de_facto_liege=1 de_jure_liege=1 }"
		 "3={ key=c_extra holder=1 de_facto_liege=1 de_jure_liege=2 }");
	world.titles.relinkDeFactoVassals();

	EXPECT_EQ("d_test", world.titles.getTitle("c_extra")->getDFLiege()->getName());
	EXPECT_EQ(1, world.titles.getTitle("k_test")->getDFVassals().size());
	EXPECT_EQ(1, world.titles.getTitle("d_test")->getDFVassals().size());
}

TEST(CK3World_TitleManagerTests, clayProvincesAndCountyDetailsAreLinked)
{
	const LinkedTitles world("1={ }",
		 "1={ key=c_alpha holder=1 de_jure_vassals={ 2 3 } }"
		 "2={ key=b_alpha_one holder=1 de_jure_liege=1 }"
		 "3={ key=b_alpha_two holder=1 de_jure_liege=1 }"
		 "4={ key=c_nf_family holder=1 }");
	std::stringstream clayInput;
	clayInput << "d_test = { color = { 1 2 3 } c_alpha = { b_alpha_one = { province = 1 } b_alpha_two = { province = 2 } } c_beta = { } }\n";
	clayInput << "c_nf_other = { landless = yes }\n";
	CK3::LandedTitlesLoader clay;
	clay.loadLandedTitles(clayInput, commonItems::Color::Factory());
	std::stringstream provinceInput;
	provinceInput << "1={ holding={ type=castle_holding } }\n";
	CK3::ProvinceManager provinces;
	provinces.loadProvinces(provinceInput);
	std::stringstream countyInput;
	countyInput << "counties={ c_alpha={ prosperity=40 } }\n";
	CK3::CountyManager counties;
	counties.loadCounties(countyInput);

	world.titles.linkLandedTitles(clay);	// c_beta and c_nf_other aren't in the save; warned and noted.
	world.titles.linkProvinces(provinces); // province 2 isn't in the save; warned.
	world.titles.linkCountyDetails(counties);

	const auto& county = world.titles.getTitle("c_alpha");
	ASSERT_TRUE(county->getLandedTitle());
	EXPECT_EQ("c_alpha", county->getLandedTitle()->getName());
	EXPECT_THAT(county->getProvinceIDs(), testing::UnorderedElementsAre(1, 2));
	ASSERT_TRUE(county->getCountyDetail());
	EXPECT_EQ(40, county->getCountyDetail()->getProsperity());
	ASSERT_TRUE(world.titles.getTitle("b_alpha_one")->getProvince());
	EXPECT_EQ("castle_holding", world.titles.getTitle("b_alpha_one")->getProvince()->getHoldingType());
	EXPECT_FALSE(world.titles.getTitle("b_alpha_two")->getProvince());
	EXPECT_THAT(world.titles.getTitle("b_alpha_two")->getProvinceIDs(), testing::ElementsAre(2));
	EXPECT_FALSE(world.titles.getTitle("c_nf_family")->getCountyDetail());
}

TEST(CK3World_TitleManagerTests, colorAndLandlessnessComeFromSaveOrClay)
{
	const LinkedTitles world("1={ }",
		 "1={ key=d_order holder=1 }"
		 "2={ key=d_painted holder=1 color=rgb { 9 9 9 } landless=yes }");
	std::stringstream clayInput;
	clayInput << "d_order = { color = { 1 2 3 } landless = yes }\n";
	CK3::LandedTitlesLoader clay;
	clay.loadLandedTitles(clayInput, commonItems::Color::Factory());
	world.titles.linkLandedTitles(clay);

	EXPECT_EQ("= rgb { 1 2 3 }", world.titles.getTitle("d_order")->getColor()->outputRgb());
	EXPECT_TRUE(world.titles.getTitle("d_order")->isLandless());
	EXPECT_EQ("= rgb { 9 9 9 }", world.titles.getTitle("d_painted")->getColor()->outputRgb());
	EXPECT_TRUE(world.titles.getTitle("d_painted")->isLandless());
}

TEST(CK3World_TitleManagerTests, coatsAreLinked)
{
	const LinkedTitles world("1={ }", "1={ key=k_test holder=1 coat_of_arms_id=5 } 2={ key=k_other holder=1 coat_of_arms_id=6 }");
	std::stringstream coatInput;
	coatInput << "coat_of_arms_manager_database={ 5={ pattern=\"pattern_solid.dds\" } }\n";
	CK3::CoatOfArmsManager coats;
	coats.loadCoats(coatInput, commonItems::Color::Factory());
	world.titles.linkCoats(coats);

	ASSERT_TRUE(world.titles.getTitle("k_test")->getCoat());
	EXPECT_EQ("pattern_solid.dds", world.titles.getTitle("k_test")->getCoat()->getPattern());
	EXPECT_FALSE(world.titles.getTitle("k_other")->getCoat());
}

TEST(CK3World_TitleManagerTests, titlesAreLocalized)
{
	const LinkedTitles world("1={ }",
		 "1={ key=k_test holder=1 title_name_data={ name=\"Kingdom of Test\" adj=\"Testian\" } }"
		 "2={ key=k_renamed holder=1 title_name_data={ name=\"Bobland\" adj=\"Bobbish\" title_history_names={ { date=1100.1.1 name=\"Bobland\" } } } }"
		 "3={ key=x_d_mc_0 holder=1 title_name_data={ name=\"The Black Company\" } }"
		 "4={ key=k_rekeyed holder=1 title_name_data={ title_history_names={ { date=1100.1.1 name=\"k_test\" } } } }");
	std::stringstream locInput;
	locInput << "l_english:\n k_test:0 \"Test\"\n k_test_adj:0 \"Testish\"\n k_renamed:0 \"Renamed\"\n";
	std::stringstream frenchInput;
	frenchInput << "l_french:\n k_test:0 \"Teste\"\n";
	CK3::LocalizationLoader loc;
	loc.loadLocalizations(locInput);
	loc.loadLocalizations(frenchInput);
	world.titles.localizeTitles(loc);

	const auto& test = world.titles.getTitle("k_test");
	EXPECT_EQ("Test", test->getLocalizedName("english"));
	EXPECT_EQ("Teste", test->getLocalizedName("french"));
	EXPECT_EQ("Test", test->getLocalizedName("german"));
	EXPECT_EQ("Testish", test->getLocalizedAdjective("english"));
	// Renamed by a player: the new name wins over the key's localization.
	EXPECT_EQ("Bobland", world.titles.getTitle("k_renamed")->getLocalizedName("english"));
	EXPECT_EQ("Bobbish", world.titles.getTitle("k_renamed")->getLocalizedAdjective("english"));
	// Dynamic titles have no localization; the save names them.
	EXPECT_EQ("The Black Company", world.titles.getTitle("x_d_mc_0")->getLocalizedName("english"));
	// Renamed to another key: that key's localization.
	EXPECT_EQ("Teste", world.titles.getTitle("k_rekeyed")->getLocalizedName("french"));
}

TEST(CK3World_TitleManagerTests, aTitleWithNoAdjectiveInSomeLanguageIsCalledByItsNameThere)
{
	const LinkedTitles world("1={ }", "1={ key=e_kambuja holder=1 }");
	std::stringstream englishInput;
	englishInput << "l_english:\n e_kambuja:0 \"Kambuja\"\n";
	std::stringstream russianInput;
	russianInput << "l_russian:\n e_kambuja:0 \"Kambuja-ru\"\n e_kambuja_adj:0 \"Kambujask\"\n";
	CK3::LocalizationLoader loc;
	loc.loadLocalizations(englishInput);
	loc.loadLocalizations(russianInput);
	world.titles.localizeTitles(loc);

	const auto& kambuja = world.titles.getTitle("e_kambuja");
	EXPECT_EQ("Kambuja", kambuja->getLocalizedAdjective("english"));
	EXPECT_EQ("Kambujask", kambuja->getLocalizedAdjective("russian"));
}

TEST(CK3World_TitleManagerTests, clanRealmsGoByTheirClanNotTheirPeople)
{
	const LinkedTitles world("1={ }",
		 "1={ key=k_permia holder=1 title_name_data={ name=\"Permia\" adj=\"Permian\" specific_title_name=\"Iljigin-Perm Mongols\" "
		 "title_history_names={ { date=1249.5.23 name=\"mongol_collective_noun\" } } } }"
		 "2={ key=k_lithuania holder=1 title_name_data={ name=\"Lithuania\" specific_title_name=\"the Pechenegs\" "
		 "title_history_names={ { date=1300.1.1 name=\"pecheneg_collective_noun\" } } } }"
		 "3={ key=e_mongolia holder=1 title_name_data={ name=\"Mongolia\" specific_title_name=\"Great Mongolia\" } }");
	std::stringstream locInput;
	locInput << "l_english:\n mongol_collective_noun:0 \"Mongols\"\n pecheneg_collective_noun:0 \"Pechenegs\"\n e_mongolia:0 \"Mongolia\"\n";
	CK3::LocalizationLoader loc;
	loc.loadLocalizations(locInput);
	world.titles.localizeTitles(loc);

	EXPECT_EQ("Iljigin-Perm Mongols", world.titles.getTitle("k_permia")->getLocalizedName("english"));
	EXPECT_EQ("Permian", world.titles.getTitle("k_permia")->getLocalizedAdjective("english"));
	EXPECT_EQ("Pechenegs", world.titles.getTitle("k_lithuania")->getLocalizedName("english"));
	// Not named after a people: the usual way.
	EXPECT_EQ("Mongolia", world.titles.getTitle("e_mongolia")->getLocalizedName("english"));
}

TEST(CK3World_TitleManagerTests, aTitleNamedAfterItsDynastyKeepsItsOwnNameAtHand)
{
	const LinkedTitles world("1={ }",
		 "1={ key=e_maghreb holder=1 title_name_data={ name=\"Maghreb\" adj=\"Maghrebi\" "
		 "title_history_names={ { date=788.1.1 name=\"e_maghreb\" } { date=1093.4.7 name=\"dynn_Almoravid\" } } } }"
		 "2={ key=k_custom holder=1 title_name_data={ name=\"Ifriqiya\" title_history_names={ { date=1100.1.1 name=\"dynn_Zirid\" } } } }"
		 "3={ key=k_france holder=1 }");
	std::stringstream englishInput;
	englishInput << "l_english:\n dynn_Almoravid:0 \"Almoravid\"\n dynn_Zirid:0 \"Zirid\"\n e_maghreb:0 \"Maghreb\"\n k_france:0 \"France\"\n";
	std::stringstream frenchInput;
	frenchInput << "l_french:\n dynn_Almoravid:0 \"Almoravide\"\n e_maghreb:0 \"Maghreb-fr\"\n e_maghreb_adj:0 \"maghrébin\"\n";
	CK3::LocalizationLoader loc;
	loc.loadLocalizations(englishInput);
	loc.loadLocalizations(frenchInput);
	world.titles.localizeTitles(loc);

	const auto& maghreb = world.titles.getTitle("e_maghreb");
	EXPECT_EQ("Almoravid", maghreb->getLocalizedName("english")); // what CK3 calls it now
	EXPECT_THAT(maghreb->getLocalizedOwnNames(), testing::UnorderedElementsAre(testing::Pair("english", "Maghreb"), testing::Pair("french", "Maghreb-fr")));
	EXPECT_THAT(maghreb->getLocalizedOwnAdjectives(), testing::UnorderedElementsAre(testing::Pair("english", "Maghreb"), testing::Pair("french", "maghrébin")));
	// No localization of its own: the save's name.
	EXPECT_THAT(world.titles.getTitle("k_custom")->getLocalizedOwnNames(), testing::ElementsAre(testing::Pair("english", "Ifriqiya")));
	// Not named after a dynasty: nothing else to call it.
	EXPECT_TRUE(world.titles.getTitle("k_france")->getLocalizedOwnNames().empty());
}
