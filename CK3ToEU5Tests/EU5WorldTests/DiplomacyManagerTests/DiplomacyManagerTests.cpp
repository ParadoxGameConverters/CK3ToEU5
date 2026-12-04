#include "DiplomacyManager/DiplomacyManager.h"
#include "gtest/gtest.h"

TEST(EU5World_DiplomacyManagerTests, aFreeRealmCanBecomeASubject)
{
	EXPECT_TRUE(EU5::DiplomacyManager::canBecomeSubject("BUR", "FRA", {}));
}

TEST(EU5World_DiplomacyManagerTests, nobodyIsTheirOwnOverlord)
{
	EXPECT_FALSE(EU5::DiplomacyManager::canBecomeSubject("FRA", "FRA", {}));
	EXPECT_FALSE(EU5::DiplomacyManager::canBecomeSubject("FRA", "", {}));
}

TEST(EU5World_DiplomacyManagerTests, oneOverlordIsEnough)
{
	EXPECT_FALSE(EU5::DiplomacyManager::canBecomeSubject("BUR", "ENG", {{"BUR", "FRA"}}));
}

TEST(EU5World_DiplomacyManagerTests, noOverlordAnswersToItsOwnSubject)
{
	// FRA over BUR over NEV: NEV can't make FRA its tributary.
	EXPECT_FALSE(EU5::DiplomacyManager::canBecomeSubject("FRA", "NEV", {{"BUR", "FRA"}, {"NEV", "BUR"}}));
	EXPECT_TRUE(EU5::DiplomacyManager::canBecomeSubject("ENG", "NEV", {{"BUR", "FRA"}, {"NEV", "BUR"}}));
}
