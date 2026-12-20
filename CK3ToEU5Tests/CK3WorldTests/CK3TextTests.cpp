#include "CK3Text.h"
#include "gtest/gtest.h"

TEST(CK3World_TextTests, textsKeepWhatThePlayerReads)
{
	EXPECT_EQ("A gift from Suldaanad Adey on the eve of coronation.",
		 CK3::cleanUpText("A gift from \x15ONCLICK:CHARACTER,1 \x15TOOLTIP:CHARACTER,1 \x15L \x15high Suldaanad\x15! \x15high "
								"Adey\x15!\x15!\x15!\x15! on the eve of coronation."));
	EXPECT_EQ("The blade reads \"Victory\".", CK3::cleanUpText("The blade reads \\\"Victory\\\"."));
	EXPECT_EQ("Plain", CK3::cleanUpText("Plain"));
}

TEST(CK3World_TextTests, aHouseNamedAfterTheHousesItBranchedFromReadsAsItsOwnName)
{
	// From an 1326 save: a Japanese cadet house, its name nested in links to the houses it came from.
	EXPECT_EQ("Ononomiya-ry\xC5\xAB",
		 CK3::cleanUpText("\x15ONCLICK:DYNASTY_HOUSE,25556 \x15TOOLTIP:DYNASTY_HOUSE,25556 \x15L; \x15ONCLICK:DYNASTY_HOUSE,12301 "
								"\x15TOOLTIP:DYNASTY_HOUSE,12301 \x15L; Ononomiya-ry\xC5\xAB\x15!\x15!\x15!\x15!\x15!\x15!"));
}
