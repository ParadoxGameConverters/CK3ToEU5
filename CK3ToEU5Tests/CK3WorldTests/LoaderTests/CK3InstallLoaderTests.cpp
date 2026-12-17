#include "CK3NamedColorLoader/CK3NamedColorLoader.h"
#include "CK3TraitLoader/CK3TraitLoader.h"
#include "HouseNameLoader/HouseNameLoader.h"
#include "LandedTitlesLoader/LandedTitlesLoader.h"
#include "ModLoader/ModFilesystem.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/ck3installation/game", {});
}

// ---------------- named colors ----------------

TEST(CK3World_NamedColorLoaderTests, colorsCanBeLoadedFromStream)
{
	std::stringstream input;
	input << "colors = {\n";
	input << "\tred = rgb { 255 0 0 }\n";
	input << "\tgrey = { 128 128 128 }\n";
	input << "}\n";
	CK3::NamedColorLoader loader;
	loader.loadNamedColors(input);

	EXPECT_EQ("= rgb { 255 0 0 }", loader.getColorFactory().getColor("red").outputRgb());
	EXPECT_EQ("= rgb { 128 128 128 }", loader.getColorFactory().getColor("grey").outputRgb());
}

TEST(CK3World_NamedColorLoaderTests, colorsCanBeLoadedFromInstallAndBrokenOnesAreSkipped)
{
	CK3::NamedColorLoader loader;
	loader.loadNamedColors(modFS);

	EXPECT_EQ("= rgb { 200 0 0 }", loader.getColorFactory().getColor("ck3_red").outputRgb());
	EXPECT_NO_THROW(static_cast<void>(loader.getColorFactory().getColor("ck3_blue")));
	EXPECT_THROW(static_cast<void>(loader.getColorFactory().getColor("broken_color")), std::exception);
}

// ---------------- landed titles ----------------

TEST(CK3World_LandedTitlesLoaderTests, titlesAreFlattenedWithDeJureLinks)
{
	CK3::NamedColorLoader colorLoader;
	colorLoader.loadNamedColors(modFS);
	CK3::LandedTitlesLoader loader;
	loader.loadLandedTitles(modFS, colorLoader.getColorFactory());

	// e_test, k_test, d_test, c_alpha, b_alpha_one, b_alpha_two, c_beta, b_beta_one, d_landless_order
	EXPECT_EQ(9, loader.getLandedTitles().size());

	const auto& eTest = loader.getLandedTitle("e_test");
	ASSERT_TRUE(eTest);
	EXPECT_EQ("c_alpha", eTest->getCapital());
	EXPECT_EQ("= rgb { 10 20 30 }", eTest->getColor()->outputRgb());
	EXPECT_FALSE(eTest->getDeJureLiege());
	EXPECT_THAT(eTest->getDeJureVassals(), testing::ElementsAre("k_test"));

	const auto& kTest = loader.getLandedTitle("k_test");
	ASSERT_TRUE(kTest);
	EXPECT_EQ("= rgb { 200 0 0 }", kTest->getColor()->outputRgb()); // named color.
	EXPECT_EQ("e_test", kTest->getDeJureLiege());

	const auto& barony = loader.getLandedTitle("b_alpha_two");
	ASSERT_TRUE(barony);
	EXPECT_EQ(2, barony->getProvinceID());
	EXPECT_EQ("c_alpha", barony->getDeJureLiege());

	const auto& landless = loader.getLandedTitle("d_landless_order");
	ASSERT_TRUE(landless);
	EXPECT_TRUE(landless->isLandless());
	EXPECT_TRUE(landless->isDefiniteForm());
	EXPECT_FALSE(loader.getLandedTitle("c_nonsense"));
}

TEST(CK3World_LandedTitlesLoaderTests, deJureCountiesAndProvincesCanBeGathered)
{
	CK3::LandedTitlesLoader loader;
	loader.loadLandedTitles(modFS, commonItems::Color::Factory());

	EXPECT_THAT(loader.getDeJureCounties("e_test"), testing::UnorderedElementsAre("c_alpha", "c_beta"));
	EXPECT_THAT(loader.getDeJureCounties("c_beta"), testing::UnorderedElementsAre("c_beta"));
	EXPECT_THAT(loader.getProvinceIDs("k_test"), testing::UnorderedElementsAre(1, 2, 3));
	EXPECT_THAT(loader.getProvinceIDs("c_alpha"), testing::UnorderedElementsAre(1, 2));
	EXPECT_TRUE(loader.getProvinceIDs("d_landless_order").empty());
}

TEST(CK3World_LandedTitlesLoaderTests, unreadableColorsDoNotStopUs)
{
	std::stringstream input;
	input << "k_odd = { color = not_a_color d_odd = { color = { 1 2 3 } } }\n";
	CK3::LandedTitlesLoader loader;
	loader.loadLandedTitles(input, commonItems::Color::Factory());

	ASSERT_TRUE(loader.getLandedTitle("d_odd"));
	EXPECT_EQ("= rgb { 1 2 3 }", loader.getLandedTitle("d_odd")->getColor()->outputRgb());
	EXPECT_TRUE(loader.getLandedTitle("k_odd"));
}

TEST(CK3World_LandedTitlesLoaderTests, modsWithReplacePathReplaceVanillaTitles)
{
	// ImperatorToCK3's Rome mod and similar replace common/landed_titles wholesale.
	const auto romeMod = Mod("Rome", "TestFiles/ck3mods/rome", {}, {"common/landed_titles"});
	const auto moddedFS = commonItems::ModFilesystem("TestFiles/ck3installation/game", {romeMod});
	CK3::LandedTitlesLoader loader;
	loader.loadLandedTitles(moddedFS, commonItems::Color::Factory());

	EXPECT_FALSE(loader.getLandedTitle("e_test"));
	ASSERT_TRUE(loader.getLandedTitle("h_rome"));
	EXPECT_EQ(10, loader.getLandedTitle("b_roma")->getProvinceID());
	EXPECT_THAT(loader.getDeJureCounties("h_rome"), testing::UnorderedElementsAre("c_roma"));
}

TEST(CK3World_LandedTitlesLoaderTests, culturalNamesAreKeyedByNameList)
{
	std::stringstream input;
	input << "k_novgorod = {\n";
	input << "\tcultural_names = {\n";
	input << "\t\tname_list_norse = cn_gardariki\n";
	input << "\t\tname_list_swedish = cn_gardariki\n";
	input << "\t}\n";
	input << "\td_novgorod = { cultural_names = { name_list_norse = cn_holmgardr } }\n";
	input << "}\n";
	CK3::LandedTitlesLoader loader;
	loader.loadLandedTitles(input, commonItems::Color::Factory());

	EXPECT_THAT(loader.getLandedTitle("k_novgorod")->getCulturalNames(),
		 testing::ElementsAre(testing::Pair("norse", "cn_gardariki"), testing::Pair("swedish", "cn_gardariki")));
	EXPECT_THAT(loader.getLandedTitle("d_novgorod")->getCulturalNames(), testing::ElementsAre(testing::Pair("norse", "cn_holmgardr")));
}

// ---------------- traits ----------------

TEST(CK3World_TraitLoaderTests, traitsAreCountedFromZeroInFileOrder)
{
	CK3::TraitLoader loader;
	loader.loadTraits(modFS);

	EXPECT_EQ(3, loader.getTraits().size());
	EXPECT_EQ("brave", loader.getTraitForID(0));
	EXPECT_EQ("craven", loader.getTraitForID(1));
	EXPECT_EQ("education_intrigue_1", loader.getTraitForID(2));
	EXPECT_FALSE(loader.getTraitForID(3));
}

TEST(CK3World_TraitLoaderTests, explicitIndexOverridesCounting)
{
	std::stringstream input;
	input << "@var = 3\n";
	input << "first = { }\n";
	input << "special = { index = 10 }\n";
	input << "second = { }\n";
	CK3::TraitLoader loader;
	loader.loadTraits(input);

	EXPECT_EQ("first", loader.getTraitForID(0));
	EXPECT_EQ("special", loader.getTraitForID(10));
	EXPECT_EQ("second", loader.getTraitForID(1));
}

// ---------------- house names ----------------

TEST(CK3World_HouseNameLoaderTests, houseNamesAndPrefixesCanBeLoaded)
{
	CK3::HouseNameLoader loader;
	loader.loadHouseNames(modFS);

	EXPECT_EQ(2, loader.size());
	EXPECT_EQ("dynn_Hauteville", loader.getNameForKey("house_hauteville"));
	EXPECT_EQ("dynnp_de", loader.getPrefixForKey("house_hauteville"));
	EXPECT_EQ("dynn_Plain", loader.getNameForKey("house_plain"));
	EXPECT_FALSE(loader.getPrefixForKey("house_plain"));
	EXPECT_FALSE(loader.getNameForKey("house_missing"));
}
