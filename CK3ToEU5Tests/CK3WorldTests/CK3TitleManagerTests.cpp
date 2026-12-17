#include "CK3LocalizationLoader/CK3LocalizationLoader.h"
#include "CharacterManager/CK3CharacterManager.h"
#include "CoatOfArmsManager/CK3CoatOfArmsManager.h"
#include "CountyManager/CountyManager.h"
#include "CultureManager/CK3CultureManager.h"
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
	world.titles.localizeTitles(loc, false);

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
	world.titles.localizeTitles(loc, false);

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
	world.titles.localizeTitles(loc, false);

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
	world.titles.localizeTitles(loc, false);

	const auto& maghreb = world.titles.getTitle("e_maghreb");
	EXPECT_EQ("Almoravid", maghreb->getLocalizedName("english")); // what CK3 calls it now
	EXPECT_THAT(maghreb->getLocalizedOwnNames(), testing::UnorderedElementsAre(testing::Pair("english", "Maghreb"), testing::Pair("french", "Maghreb-fr")));
	EXPECT_THAT(maghreb->getLocalizedOwnAdjectives(), testing::UnorderedElementsAre(testing::Pair("english", "Maghreb"), testing::Pair("french", "maghrébin")));
	// No localization of its own: the save's name.
	EXPECT_THAT(world.titles.getTitle("k_custom")->getLocalizedOwnNames(), testing::ElementsAre(testing::Pair("english", "Ifriqiya")));
	// Not named after a dynasty: nothing else to call it.
	EXPECT_TRUE(world.titles.getTitle("k_france")->getLocalizedOwnNames().empty());
}

namespace
{
// Norse kings in Novgorod and Sweden, a Norse king in renamed Kiev, a Slavic king in Polotsk, from an 868 save. k_sweden's Norse
// name comes from a mod that gives it no adjective.
struct CulturallyNamedTitles
{
	LinkedTitles world;
	CK3::CultureManager cultures;
	CK3::LandedTitlesLoader clay;
	CK3::LocalizationLoader loc;

	CulturallyNamedTitles():
		 world("1={ culture=0 } 2={ culture=1 }",
			  "1={ key=k_novgorod holder=1 title_name_data={ name=\"Garðariki\" adj=\"Garðarikian\" "
			  "title_history_names={ { date=867.1.1 name=\"k_novgorod\" } } } }"
			  "2={ key=k_sweden holder=1 title_name_data={ name=\"Svíþjóð\" adj=\"Swedish\" } }"
			  "3={ key=k_kiev holder=1 title_name_data={ name=\"Kœnugarðr\" title_history_names={ { date=880.1.1 name=\"k_ruthenia\" } } } }"
			  "4={ key=k_polotsk holder=2 title_name_data={ name=\"Polotsk\" adj=\"Polotskian\" } }")
	{
		std::stringstream cultureInput;
		cultureInput << "cultures={ 0={ name=\"norse\" name_list=name_list_norse } 1={ name=\"severian\" name_list=name_list_severian } }\n";
		cultures.loadCultures(cultureInput, commonItems::Color::Factory());
		world.characters.linkCultures(cultures);

		std::stringstream clayInput;
		clayInput << "k_novgorod = { cultural_names = { name_list_norse = cn_gardariki } }\n";
		clayInput << "k_sweden = { cultural_names = { name_list_norse = cn_svithjod } }\n";
		clayInput << "k_kiev = { cultural_names = { name_list_norse = cn_koenugardr } }\n";
		clayInput << "k_polotsk = { cultural_names = { name_list_norse = cn_palteskja } }\n";
		clay.loadLandedTitles(clayInput, commonItems::Color::Factory());
		world.titles.linkLandedTitles(clay);

		std::stringstream englishInput;
		englishInput << "l_english:\n";
		englishInput << " k_novgorod:0 \"Novgorod\"\n k_novgorod_adj:0 \"Novgorodian\"\n";
		englishInput << " cn_gardariki:0 \"Garðariki\"\n cn_gardariki_adj:0 \"Garðarikian\"\n";
		englishInput << " k_sweden:0 \"Sweden\"\n k_sweden_adj:0 \"Swedish\"\n cn_svithjod:0 \"Svíþjóð\"\n";
		englishInput << " k_ruthenia:0 \"Ruthenia\"\n cn_koenugardr:0 \"Kœnugarðr\"\n";
		englishInput << " k_polotsk:0 \"Polotsk\"\n k_polotsk_adj:0 \"Polotskian\"\n cn_palteskja:0 \"Palteskja\"\n";
		std::stringstream russianInput;
		russianInput << "l_russian:\n k_novgorod:0 \"Новгород\"\n cn_gardariki:0 \"Гардарики\"\n cn_gardariki_adj:0 \"Гардарикск\"\n";
		loc.loadLocalizations(englishInput);
		loc.loadLocalizations(russianInput);
	}
};
} // namespace

TEST(CK3World_TitleManagerTests, aTitleGoesByItsHoldersCulturesNameInEveryLanguage)
{
	const CulturallyNamedTitles titles;
	titles.world.titles.localizeTitles(titles.loc, true);

	const auto& novgorod = titles.world.titles.getTitle("k_novgorod");
	EXPECT_EQ("Garðariki", novgorod->getLocalizedName("english"));
	EXPECT_EQ("Гардарики", novgorod->getLocalizedName("russian"));
	EXPECT_EQ("Garðarikian", novgorod->getLocalizedAdjective("english"));
	EXPECT_EQ("Гардарикск", novgorod->getLocalizedAdjective("russian"));
	// EU5 tags are matched by what it is called otherwise.
	EXPECT_EQ("Novgorod", novgorod->getCanonicalName());
}

TEST(CK3World_TitleManagerTests, aCulturalNameWithoutAnAdjectiveBorrowsTheTitlesOwn)
{
	const CulturallyNamedTitles titles;
	titles.world.titles.localizeTitles(titles.loc, true);

	const auto& sweden = titles.world.titles.getTitle("k_sweden");
	EXPECT_EQ("Svíþjóð", sweden->getLocalizedName("english"));
	EXPECT_EQ("Swedish", sweden->getLocalizedAdjective("english"));
}

TEST(CK3World_TitleManagerTests, aRenamedTitleKeepsItsNewNameOverTheCulturalOne)
{
	const CulturallyNamedTitles titles;
	titles.world.titles.localizeTitles(titles.loc, true);

	EXPECT_EQ("Ruthenia", titles.world.titles.getTitle("k_kiev")->getLocalizedName("english"));
}

TEST(CK3World_TitleManagerTests, aCultureWithoutANameForTheTitleUsesItsOwn)
{
	const CulturallyNamedTitles titles;
	titles.world.titles.localizeTitles(titles.loc, true);

	const auto& polotsk = titles.world.titles.getTitle("k_polotsk");
	EXPECT_EQ("Polotsk", polotsk->getLocalizedName("english"));
	EXPECT_EQ("Polotskian", polotsk->getLocalizedAdjective("english"));
	EXPECT_FALSE(polotsk->getCanonicalName());
}

TEST(CK3World_TitleManagerTests, culturalNamesCanBeTurnedOff)
{
	const CulturallyNamedTitles titles;
	titles.world.titles.localizeTitles(titles.loc, false);

	EXPECT_EQ("Novgorod", titles.world.titles.getTitle("k_novgorod")->getLocalizedName("english"));
	EXPECT_EQ("Новгород", titles.world.titles.getTitle("k_novgorod")->getLocalizedName("russian"));
	EXPECT_EQ("Novgorodian", titles.world.titles.getTitle("k_novgorod")->getLocalizedAdjective("english"));
	EXPECT_EQ("Sweden", titles.world.titles.getTitle("k_sweden")->getLocalizedName("english"));
}

TEST(CK3World_TitleManagerTests, aNameOnlyTheSaveKnowsIsTakenFromTheSave)
{
	// A mod we can't read gave k_holmgard a Norse name: no cultural_names for it here, and the save's name is in no localization.
	const LinkedTitles world("1={ }",
		 "1={ key=k_holmgard holder=1 title_name_data={ name=\"Hólmgarðr\" adj=\"Hólmgarðian\" } }"
		 "2={ key=k_german holder=1 title_name_data={ name=\"Schweden\" adj=\"schwedisch\" } }"
		 "3={ key=k_sweden holder=1 title_name_data={ name=\"Svíþjóð\" adj=\"Swedish\" } }");
	std::stringstream englishInput;
	englishInput << "l_english:\n k_holmgard:0 \"Holmgard\"\n k_german:0 \"Sweden\"\n k_sweden:0 \"Sweden\"\n k_sweden_adj:0 \"Swedish\"\n";
	std::stringstream germanInput;
	germanInput << "l_german:\n k_german:0 \"Schweden\"\n k_sweden_adj:0 \"schwedisch\"\n";
	CK3::LocalizationLoader loc;
	loc.loadLocalizations(englishInput);
	loc.loadLocalizations(germanInput);
	world.titles.localizeTitles(loc, true);

	EXPECT_EQ("Hólmgarðr", world.titles.getTitle("k_holmgard")->getLocalizedName("english"));
	EXPECT_EQ("Hólmgarðian", world.titles.getTitle("k_holmgard")->getLocalizedAdjective("english"));
	EXPECT_EQ("Holmgard", world.titles.getTitle("k_holmgard")->getCanonicalName());
	// Still Swedish, in every language that has a word for it.
	EXPECT_EQ("Svíþjóð", world.titles.getTitle("k_sweden")->getLocalizedName("english"));
	EXPECT_EQ("schwedisch", world.titles.getTitle("k_sweden")->getLocalizedAdjective("german"));
	// A German game names it in German, which localization knows: nothing unusual about that.
	EXPECT_EQ("Sweden", world.titles.getTitle("k_german")->getLocalizedName("english"));
	EXPECT_EQ("Schweden", world.titles.getTitle("k_german")->getLocalizedName("german"));
}
