#include "CharacterManager/CharacterManager.h"
#include "gtest/gtest.h"

TEST(EU5World_CharacterManagerTests, skillsBecomeAbilities)
{
	EXPECT_EQ(40, EU5::CharacterManager::toAbility(8, 4));
	EXPECT_EQ(100, EU5::CharacterManager::toAbility(20, 10));
	EXPECT_EQ(100, EU5::CharacterManager::toAbility(40, 30)); // the great are no greater than 100
	EXPECT_EQ(0, EU5::CharacterManager::toAbility(-3, 0));	 // the drunk no worse than 0
}

TEST(EU5World_CharacterManagerTests, birthdaysMoveWithTheStart)
{
	EXPECT_EQ(date("1408.3.4"), EU5::CharacterManager::shiftDate(date("1290.3.4"), 118));
	EXPECT_EQ(date("1290.3.4"), EU5::CharacterManager::shiftDate(date("1290.3.4"), 0));
	EXPECT_EQ(date("1293.2.28"), EU5::CharacterManager::shiftDate(date("1292.2.29"), 1));
}

TEST(EU5World_CharacterManagerTests, keysAreLowercaseAndPlain)
{
	EXPECT_EQ("birger", EU5::CharacterManager::sanitizeKey("Birger"));
	EXPECT_EQ("jean_baptiste", EU5::CharacterManager::sanitizeKey("Jean-Baptiste"));
	EXPECT_EQ("lfgifu", EU5::CharacterManager::sanitizeKey("\xC3\x86lfgifu"));
	EXPECT_EQ("", EU5::CharacterManager::sanitizeKey("\xC3\x86"));
}
