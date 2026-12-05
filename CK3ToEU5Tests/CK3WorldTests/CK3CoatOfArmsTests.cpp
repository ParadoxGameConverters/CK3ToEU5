#include "CoatOfArmsManager/CK3CoatOfArmsManager.h"
#include "TitleManager/TitleManager.h"
#include "gtest/gtest.h"

namespace
{
commonItems::Color::Factory makeFactory()
{
	commonItems::Color::Factory factory;
	factory.addNamedColor("red", commonItems::Color(std::array{200, 0, 0}));
	factory.addNamedColor("yellow", commonItems::Color(std::array{255, 200, 0}));
	factory.addNamedColor("green", commonItems::Color(std::array{0, 128, 0}));
	return factory;
}
} // namespace

TEST(CK3World_CoatOfArmsTests, coatCanBeLoadedFromSave)
{
	// From an 1178 save, anonymised.
	std::stringstream input;
	input << "pattern=\"pattern_solid.dds\"\n";
	input << "color1=red\n";
	input << "color2=yellow\n";
	input << "colored_emblem={\n";
	input << "\tcolor1=yellow\n";
	input << "\ttexture=\"ce_crown_small.dds\"\n";
	input << "\tinstance={ position={ 0.431 0.1 } scale={ 0.1 0.1 } rotation=12 }\n";
	input << "\tinstance={ position={ 0.569 0.1 } scale={ 0.1 0.1 } rotation=348 depth=2.5 }\n";
	input << "}\n";
	input << "textured_emblem={ texture=\"te_lion.dds\" }\n";
	const auto factory = makeFactory();
	const CK3::CoatOfArms coat(input, 2, factory);

	EXPECT_EQ(2, coat.getID());
	EXPECT_EQ("pattern_solid.dds", coat.getPattern());
	EXPECT_EQ("= rgb { 200 0 0 }", coat.getColor1()->outputRgb());
	EXPECT_EQ("= rgb { 255 200 0 }", coat.getColor2()->outputRgb());
	EXPECT_FALSE(coat.getColor3());
	ASSERT_EQ(1, coat.getColoredEmblems().size());
	const auto& emblem = coat.getColoredEmblems()[0];
	EXPECT_EQ("ce_crown_small.dds", emblem.getTexture());
	ASSERT_EQ(2, emblem.getInstances().size());
	EXPECT_EQ(12, emblem.getInstances()[0].getRotation());
	EXPECT_EQ(2.5, emblem.getInstances()[1].getDepth());
	EXPECT_DOUBLE_EQ(0.569, emblem.getInstances()[1].getPosition()[0]);
	ASSERT_EQ(1, coat.getTexturedEmblems().size());
	EXPECT_EQ("te_lion.dds", coat.getTexturedEmblems()[0].getTexture());
}

TEST(CK3World_CoatOfArmsTests, instancesWithoutPositionAreCentered)
{
	std::stringstream input;
	input << "texture=\"ce_cross.dds\" color1=green instance={ rotation=90 }\n";
	const auto factory = makeFactory();
	const CK3::Emblem emblem(input, factory);

	ASSERT_EQ(1, emblem.getInstances().size());
	EXPECT_DOUBLE_EQ(0.5, emblem.getInstances()[0].getPosition()[0]);
	EXPECT_DOUBLE_EQ(1.0, emblem.getInstances()[0].getScale()[0]);
}

TEST(CK3World_CoatOfArmsTests, unknownColorsFallBackToBlack)
{
	std::stringstream input;
	input << "texture=\"ce_cross.dds\" color1=nonsense\n";
	const CK3::Emblem emblem(input, makeFactory());

	ASSERT_TRUE(emblem.getColor1());
	EXPECT_EQ("= rgb { 0 0 0 }", emblem.getColor1()->outputRgb());
}

TEST(CK3World_CoatOfArmsTests, subCoatsAreLoaded)
{
	std::stringstream input;
	input << "pattern=\"pattern_solid.dds\" color1=red\n";
	input << "sub={ pattern=\"pattern_checkers.dds\" color1=green }\n";
	input << "instance={ offset={ 0.5 0 } }\n";
	const CK3::CoatOfArms coat(input, 5, makeFactory());

	ASSERT_EQ(1, coat.getSubs().size());
	EXPECT_EQ("pattern_checkers.dds", coat.getSubs()[0]->getPattern());
	ASSERT_EQ(1, coat.getInstances().size());
	EXPECT_DOUBLE_EQ(0.5, coat.getInstances()[0].getOffset()[0]);
}

TEST(CK3World_CoatOfArmsTests, managerLoadsDatabaseAndSkipsJunk)
{
	std::stringstream input;
	input << "coat_of_arms_manager_database={\n";
	input << "\t0={ pattern=\"pattern_solid.dds\" color1=green }\n";
	input << "\t1={ pattern=\"pattern_solid.dds\" color1=red parent=\"k_test\" }\n";
	input << "\t2=none\n";
	input << "}\n";
	input << "next_id=3\n";
	CK3::CoatOfArmsManager manager;
	manager.loadCoats(input, makeFactory());

	EXPECT_EQ(2, manager.getCoats().size());
	ASSERT_TRUE(manager.getCoat(1));
	EXPECT_EQ("k_test", manager.getCoat(1)->getParentName());
	EXPECT_FALSE(manager.getCoat(2));
}

TEST(CK3World_CoatOfArmsTests, parentsAreLinkedThroughTitles)
{
	std::stringstream coatInput;
	coatInput << "coat_of_arms_manager_database={\n";
	coatInput << "\t0={ pattern=\"pattern_solid.dds\" color1=green }\n";
	coatInput << "\t1={ parent=\"k_test\" }\n";
	coatInput << "\t2={ parent=\"k_missing\" }\n";
	coatInput << "\t3={ parent=\"k_coatless\" }\n";
	coatInput << "}\n";
	CK3::CoatOfArmsManager coatManager;
	coatManager.loadCoats(coatInput, makeFactory());

	std::stringstream titleInput;
	titleInput << "landed_titles={\n";
	titleInput << "\t10={ key=k_test holder=1 coat_of_arms_id=0 }\n";
	titleInput << "\t11={ key=k_coatless holder=1 }\n";
	titleInput << "}\n";
	CK3::TitleManager titleManager;
	titleManager.loadTitles(titleInput, makeFactory());

	coatManager.linkParents(titleManager);

	ASSERT_TRUE(coatManager.getCoat(1)->getParent());
	EXPECT_EQ(0, coatManager.getCoat(1)->getParent()->getID());
	EXPECT_FALSE(coatManager.getCoat(2)->getParent()); // dangling title, warned.
	EXPECT_FALSE(coatManager.getCoat(3)->getParent()); // title without a coat, warned.
}
