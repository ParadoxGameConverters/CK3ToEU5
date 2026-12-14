#include "ArtifactManager/ArtifactManager.h"
#include "gtest/gtest.h"

TEST(CK3World_ArtifactTests, artifactsKnowWhatTheyAreWhoHasThemAndSinceWhen)
{
	std::stringstream input;
	input << "artifacts={ 150994946={ name=\"Prize Necklace\" description=\"An extravagant necklace.\" type=necklace rarity=illustrious ";
	input << "owner=17047666 quality=90 wealth=103 history={ entries={ { type=inherited date=1317.9.25 actor=1 } ";
	input << "{ type=prize_created date=1236.1.21 } } } modifiers={ artifact_monthly_minor_prestige_7_modifier } } ";
	input << "50331648={ name=\"Old Pelt\" type=animal_hide rarity=common } 7=none }";
	CK3::ArtifactManager artifacts;
	artifacts.loadArtifacts(input);

	ASSERT_EQ(2, artifacts.getArtifacts().size());
	const auto& necklace = artifacts.getArtifacts().at(150994946);
	EXPECT_EQ("Prize Necklace", necklace.getName());
	EXPECT_EQ("An extravagant necklace.", necklace.getDescription());
	EXPECT_EQ("necklace", necklace.getType());
	EXPECT_EQ("illustrious", necklace.getRarity());
	EXPECT_EQ(17047666, necklace.getOwnerID());
	EXPECT_EQ(90, necklace.getQuality());
	EXPECT_EQ(date("1236.1.21"), necklace.getCreationDate()); // the oldest entry, wherever it is in the list.

	const auto& pelt = artifacts.getArtifacts().at(50331648);
	EXPECT_FALSE(pelt.getOwnerID());
	EXPECT_FALSE(pelt.getCreationDate());
}

TEST(CK3World_ArtifactTests, textsKeepWhatThePlayerReads)
{
	EXPECT_EQ("A gift from Suldaanad Adey on the eve of coronation.",
		 CK3::Artifact::cleanUpText("A gift from \x15ONCLICK:CHARACTER,1 \x15TOOLTIP:CHARACTER,1 \x15L \x15high Suldaanad\x15! \x15high "
											 "Adey\x15!\x15!\x15!\x15! on the eve of coronation."));
	EXPECT_EQ("The blade reads \"Victory\".", CK3::Artifact::cleanUpText("The blade reads \\\"Victory\\\"."));
	EXPECT_EQ("Plain", CK3::Artifact::cleanUpText("Plain"));
}
