#include "CK3LocalizationLoader/CK3LocalizationLoader.h"
#include "ModLoader/ModFilesystem.h"
#include "gtest/gtest.h"

namespace
{
const auto modFS = commonItems::ModFilesystem("TestFiles/ck3installation/game", {});
}

TEST(CK3World_LocalizationLoaderTests, localizationsCanBeLoadedFromStream)
{
	std::stringstream input;
	input << "\xEF\xBB\xBFl_english:\n";
	input << " # a comment\n";
	input << " k_england:0 \"England\"\n";
	input << " k_england_adj: \"English\"\n";
	CK3::LocalizationLoader loader;
	loader.loadLocalizations(input);

	EXPECT_EQ(2, loader.size());
	EXPECT_EQ("England", loader.getTextForKey("k_england", "english"));
	EXPECT_EQ("English", loader.getTextForKey("k_england_adj", "english"));
	EXPECT_FALSE(loader.getTextForKey("k_france", "english"));
}

TEST(CK3World_LocalizationLoaderTests, missingLanguageFallsBackToEnglish)
{
	std::stringstream input;
	input << "l_english:\n k_england:0 \"England\"\n";
	CK3::LocalizationLoader loader;
	loader.loadLocalizations(input);

	EXPECT_EQ("England", loader.getTextForKey("k_england", "german"));
}

TEST(CK3World_LocalizationLoaderTests, firstWordWinsUnlessReplaced)
{
	std::stringstream first;
	first << "l_english:\n key:0 \"First\"\n";
	std::stringstream second;
	second << "l_english:\n key:0 \"Second\"\n";
	std::stringstream replacement;
	replacement << "l_english:\n key:0 \"Replacement\"\n";
	CK3::LocalizationLoader loader;
	loader.loadLocalizations(first);
	loader.loadLocalizations(second);
	EXPECT_EQ("First", loader.getTextForKey("key", "english"));

	loader.loadLocalizationsWithReplace(replacement);
	EXPECT_EQ("Replacement", loader.getTextForKey("key", "english"));
}

TEST(CK3World_LocalizationLoaderTests, nestedKeysAreUnravelledAndMarkupStripped)
{
	std::stringstream input;
	input << "l_english:\n";
	input << " k_test:0 \"Test\"\n";
	input << " nested:0 \"$k_test$ Reborn\"\n";
	input << " suffixed:0 \"$k_test|U$ Again\"\n";
	input << " missing:0 \"$nobody$ Home\"\n";
	input << " marked:0 \"#EMP Emphasized#!\"\n";
	CK3::LocalizationLoader loader;
	loader.loadLocalizations(input);

	EXPECT_EQ("$k_test$ Reborn", loader.getTextForKey("nested", "english")); // raw text stays raw.
	EXPECT_EQ("Test Reborn", loader.getLocalizedName("nested", "english"));
	EXPECT_EQ("Test Again", loader.getLocalizedName("suffixed", "english"));
	EXPECT_EQ("nobody Home", loader.getLocalizedName("missing", "english"));
	EXPECT_EQ("Emphasized", loader.getLocalizedName("marked", "english"));
	EXPECT_EQ("Emphasized", CK3::LocalizationLoader::cleanLocMarkups("#EMP Emphasized#!"));
}

TEST(CK3World_LocalizationLoaderTests, selfReferencingKeysDoNotLoopForever)
{
	std::stringstream input;
	input << "l_english:\n loop:0 \"$loop$\"\n";
	CK3::LocalizationLoader loader;
	loader.loadLocalizations(input);

	EXPECT_NO_THROW(static_cast<void>(loader.getLocalizedName("loop", "english")));
}

TEST(CK3World_LocalizationLoaderTests, localizationsCanBeLoadedFromInstallInAllLanguages)
{
	CK3::LocalizationLoader loader;
	loader.loadLocalizations(modFS);

	EXPECT_EQ("Kingdom of Test", loader.getTextForKey("k_test", "english"));
	EXPECT_EQ("Royaume de Test", loader.getTextForKey("k_test", "french"));
	EXPECT_EQ("Kingdom of Test Reborn", loader.getLocalizedName("nested_title", "english"));
	EXPECT_EQ("Replaced", loader.getTextForKey("replaced_key", "english")); // from the replace folder.

	const auto& names = loader.getLocalizedNames("k_test");
	ASSERT_TRUE(names);
	EXPECT_EQ(2, names->size());
	EXPECT_EQ("Royaume de Test", names->at("french"));
}
