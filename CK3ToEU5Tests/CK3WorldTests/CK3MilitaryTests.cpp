#include "MilitaryManager/MilitaryManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(CK3World_MilitaryTests, raisedMenAreCountedThroughArmiesAndUnits)
{
	CK3::MilitaryManager military;
	std::stringstream units("1={ type=army owner=7 army=10 } 2={ type=army owner=8 army=11 } 3=none");
	std::stringstream armies(
		 "regiments={ 0={ origin=1 max=5 } }"
		 "army_regiments={ 100={ cached={ current=600 max=700 } army=10 } 101={ cached={ current=150 } army=10 } "
		 "102={ cached={ current=900 } army=11 } 103={ cached={ current=50 } army=99 } 104=none }"
		 "armies={ 10={ regiments={ 100 101 } unit=1 } 11={ unit=2 } 12={ unit=55 } 13=none }");
	military.loadUnits(units);
	military.loadArmies(armies);

	EXPECT_EQ(750, military.getRaisedMen(7));
	EXPECT_EQ(900, military.getRaisedMen(8));
	EXPECT_EQ(0, military.getRaisedMen(9)); // nobody's army 99 or unit 55 count for no one.
}

TEST(CK3World_MilitaryTests, everyoneInAnActiveWarIsAtWar)
{
	CK3::MilitaryManager military;
	std::stringstream wars(
		 "active_wars={ 1=none 2={ attacker={ participants={ { character=7 date=1325.5.1 } { character=8 } } casualties={ attrition=3 } } "
		 "defender={ participants={ { character=9 contribution={ 0 0 0 } } } } casus_belli={ attacker=7 defender=9 } } }");
	military.loadWars(wars);

	EXPECT_THAT(military.getBelligerents(), testing::UnorderedElementsAre(7, 8, 9));
	EXPECT_TRUE(military.isAtWar(8));
	EXPECT_FALSE(military.isAtWar(10));
}

TEST(CK3World_MilitaryTests, warsKnowTheirSidesLeadersTargetsAndStart)
{
	CK3::MilitaryManager military;
	std::stringstream wars(
		 "active_wars={ 1=none 2={ attacker={ participants={ { character=8 } { character=7 } { character=8 } } } "
		 "defender={ participants={ { character=9 } } } start_date=1325.5.1 "
		 "casus_belli={ type=individual_county_de_jure_cb targeted_titles={ 17810 17811 } attacker=7 defender=9 } } "
		 "3={ attacker={ participants={ { character=10 } } } defender={ participants={ } } } }");
	military.loadWars(wars);

	ASSERT_EQ(1, military.getWars().size()); // the one-sided war is no war.
	const auto& war = military.getWars()[0];
	EXPECT_EQ(7, war.getAttacker());
	EXPECT_EQ(9, war.getDefender());
	EXPECT_THAT(war.getAttackers(), testing::ElementsAre(8, 7));
	EXPECT_THAT(war.getDefenders(), testing::ElementsAre(9));
	EXPECT_THAT(war.getTargetedTitles(), testing::ElementsAre(17810, 17811));
	EXPECT_EQ(date("1325.5.1"), war.getStartDate());
	EXPECT_EQ("individual_county_de_jure_cb", war.getCasusBelli());
}

TEST(CK3World_MilitaryTests, relationsYieldAlliancesAndTheLatestTruceEnd)
{
	CK3::MilitaryManager military;
	std::stringstream relations(
		 "active_relations={ { first=20 second=10 alliances={ { allied_through_0=20 allied_through_1=10 } } } "
		 "{ first=30 second=40 truce_0={ date=1328.4.5 name=\"x\" } truce_1={ date=1330.1.1 } } "
		 "{ first=50 second=60 alliances={ } } { first=70 second=70 alliances={ { allied_through_0=70 } } } { first=80 } }");
	military.loadRelations(relations);

	EXPECT_THAT(military.getAlliances(), testing::ElementsAre(std::pair<long long, long long>{10, 20}));
	ASSERT_EQ(1, military.getTruces().size());
	EXPECT_EQ(date("1330.1.1"), military.getTruces().at({30, 40}));
}

TEST(CK3World_MilitaryTests, opinionsYieldTheScriptedRelationsBetweenCharacters)
{
	CK3::MilitaryManager military;
	std::stringstream opinions(
		 "active_opinions={ { owner=10 target=20 temporary_opinion={ modifier=feast_opinion value=10 } "
		 "scripted_relations={ rival={ flags=\"AA==\" } nemesis={ } } } "
		 "{ owner=30 target=40 temporary_opinion={ modifier=feast_opinion value=10 } } " // only an opinion, no relation
		 "{ owner=50 target=50 scripted_relations={ friend={ } } } { owner=60 scripted_relations={ friend={ } } } }");
	military.loadOpinions(opinions);

	ASSERT_EQ(1, military.getScriptedRelations().size());
	EXPECT_THAT(military.getScriptedRelations().at({10, 20}), testing::UnorderedElementsAre("rival", "nemesis"));
}
