#include "CK3LocalizationLoader/CK3LocalizationLoader.h"
#include "ModLoader/ModFilesystem.h"
#include "NameListLoader/NameListLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(CK3World_NameListLoaderTests, namesComeLooseOrWeightedAndOnlyOnce)
{
	std::stringstream input;
	input << "@weight = 5\n";
	input << "name_list_saxon = {\n";
	input << "\tcadet_dynasty_names = { { \"dynnp_von\" \"dynn_Wettin\" } }\n";
	input << "\tmale_names = { Abo Adalbert GO_dke 10 = { Bruno Abo } }\n";
	input << "\tfemale_names = { 10 = { Ada } 5 = { \"Bertha von Sachsen\" } }\n";
	input << "}\n";
	input << "name_list_empty = { cadet_dynasty_names = { } }\n";
	CK3::NameListLoader loader;
	loader.loadNameLists(input);

	EXPECT_EQ(1, loader.size()); // A list without names is no list.
	const auto& saxon = loader.getNameList("saxon");
	ASSERT_TRUE(saxon);
	EXPECT_THAT(saxon->getMaleNames(), testing::ElementsAre("Abo", "Adalbert", "GO_dke", "Bruno"));
	EXPECT_THAT(saxon->getFemaleNames(), testing::ElementsAre("Ada", "Bertha von Sachsen"));
	EXPECT_FALSE(loader.getNameList("name_list_saxon"));
}

TEST(CK3World_NameListLoaderTests, theFirstListOfAFileIsFoundDespiteTheByteOrderMark)
{
	// CK3's name list files all start with a BOM, and with a list right behind it.
	CK3::NameListLoader loader;
	loader.loadNameLists(commonItems::ModFilesystem("TestFiles/ck3installation/game", {}));

	EXPECT_EQ(2, loader.size());
	ASSERT_TRUE(loader.getNameList("saxon"));
	EXPECT_THAT(loader.getNameList("saxon")->getMaleNames(), testing::ElementsAre("Abo", "Adalbert"));
	EXPECT_TRUE(loader.getNameList("bavarian"));
}

TEST(CK3World_NameListLoaderTests, namesAreLocalizedWhereCK3Can)
{
	std::stringstream input("name_list_saxon = { male_names = { Abo GO_dke } female_names = { Ada } }");
	CK3::NameListLoader loader;
	loader.loadNameLists(input);
	std::stringstream locInput;
	locInput << "l_english:\n GO_dke:0 \"Gödke\"\n Abo:0 \"Abo\"\n";
	CK3::LocalizationLoader localizationLoader;
	localizationLoader.loadLocalizations(locInput);
	loader.localizeNames(localizationLoader);

	EXPECT_EQ("Gödke", loader.getNameLocalizations().at("GO_dke").at("english"));
	EXPECT_TRUE(loader.getNameLocalizations().contains("Abo"));
	EXPECT_FALSE(loader.getNameLocalizations().contains("Ada"));
}
