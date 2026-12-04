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
