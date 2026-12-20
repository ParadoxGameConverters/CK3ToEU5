#include "CharacterManager/EU5Character.h"
#include "CoatOfArmsManager/CK3CoatOfArms.h"
#include "CoatOfArmsManager/CoatOfArmsManager.h"
#include "CountryManager/EU5Country.h"
#include "TitleManager/Title.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
std::shared_ptr<CK3::CoatOfArms> makeCoat(const std::string& definition, const long long id)
{
	std::stringstream input(definition);
	return std::make_shared<CK3::CoatOfArms>(input, id, commonItems::Color::Factory());
}

std::shared_ptr<EU5::Country> makeRealmWithCoat(const std::string& tag, const std::string& title, const std::string& coat)
{
	std::stringstream titleInput("key=" + title);
	const auto ck3Title = std::make_shared<CK3::Title>(titleInput, 1, commonItems::Color::Factory());
	ck3Title->setCoat(makeCoat(coat, 1));
	auto country = std::make_shared<EU5::Country>(tag);
	country->setSourceTitle(ck3Title);
	return country;
}
} // namespace

TEST(EU5World_CoatOfArmsManagerTests, coatIsWrittenAsCK3HadIt)
{
	const auto& coat = makeCoat(
		 "pattern=\"pattern_solid.dds\" color1=rgb { 255 0 0 } color2=rgb { 255 255 0 } "
		 "colored_emblem={ texture=\"ce_lion.dds\" color1=rgb { 0 0 0 } mask={ 1 } instance={ position={ 0.5 0.4 } scale={ 0.8 0.8 } rotation=45 } }",
		 1);

	const auto& body = EU5::CoatOfArmsManager::writeCoat(*coat, "\t");

	EXPECT_THAT(body, testing::HasSubstr("\tpattern = \"pattern_solid.dds\"\n"));
	EXPECT_THAT(body, testing::HasSubstr("\t color1 = rgb { 255 0 0 } color2 = rgb { 255 255 0 }\n"));
	EXPECT_THAT(body, testing::HasSubstr("\tcolored_emblem = {\n\t\ttexture = \"ce_lion.dds\"\n\t\t color1 = rgb { 0 0 0 }\n\t\tmask = { 1 }\n"));
	EXPECT_THAT(body, testing::HasSubstr("\t\tinstance = { position = { 0.5 0.4 } scale = { 0.8 0.8 } rotation = 45 }\n"));
}

TEST(EU5World_CoatOfArmsManagerTests, aCoatWithoutPatternBorrowsItsParents)
{
	const auto& parent = makeCoat("pattern=\"pattern_horizontal_split_01.dds\" color1=rgb { 1 2 3 } colored_emblem={ texture=\"ce_cross.dds\" }", 1);
	const auto& child = makeCoat("color1=rgb { 9 9 9 }", 2);
	child->setParent(parent);

	const auto& body = EU5::CoatOfArmsManager::writeCoat(*child, "");

	EXPECT_THAT(body, testing::HasSubstr("pattern = \"pattern_horizontal_split_01.dds\"\n"));
	EXPECT_THAT(body, testing::HasSubstr(" color1 = rgb { 9 9 9 }"));
	EXPECT_THAT(body, testing::HasSubstr("texture = \"ce_cross.dds\""));
}

TEST(EU5World_CoatOfArmsManagerTests, everyTextureIsFoundSubsIncluded)
{
	const auto& coat = makeCoat(
		 "pattern=\"pattern_solid.dds\" textured_emblem={ texture=\"te_shield.dds\" } "
		 "sub={ pattern=\"pattern_checkers.dds\" colored_emblem={ texture=\"ce_lily.dds\" } }",
		 1);

	EXPECT_THAT(EU5::CoatOfArmsManager::getTextures(*coat),
		 testing::UnorderedElementsAre("gfx/coat_of_arms/patterns/pattern_solid.dds",
			  "gfx/coat_of_arms/textured_emblems/te_shield.dds",
			  "gfx/coat_of_arms/patterns/pattern_checkers.dds",
			  "gfx/coat_of_arms/colored_emblems/ce_lily.dds"));
}

TEST(EU5World_CoatOfArmsManagerTests, squareCK3TexturesAreNarrowedToTheFlag)
{
	const auto& coat = makeCoat(
		 "pattern=\"pattern_solid.dds\" "
		 "colored_emblem={ texture=\"ce_ck3_lion.dds\" instance={ position={ 0.3 0.4 } scale={ -0.6 0.6 } } } "
		 "colored_emblem={ texture=\"ce_ck3_lion.dds\" } "
		 "colored_emblem={ texture=\"ce_eu5_cross.dds\" instance={ scale={ 0.6 0.6 } } }",
		 1);

	const auto& body = EU5::CoatOfArmsManager::writeCoat(*coat, "", {"gfx/coat_of_arms/colored_emblems/ce_ck3_lion.dds"});

	// Narrowed around its own centre, mirrored as it was.
	EXPECT_THAT(body, testing::HasSubstr("\tinstance = { position = { 0.3 0.4 } scale = { -0.4 0.6 } }\n"));
	// CK3's default instance is the whole shield; on the flag, the middle two thirds.
	EXPECT_THAT(body, testing::HasSubstr("\tinstance = { scale = { 0.666667 1 } }\n"));
	// EU5's own textures are drawn for the flag already.
	EXPECT_THAT(body, testing::HasSubstr("scale = { 0.6 0.6 } }\n"));
}

TEST(EU5World_CoatOfArmsManagerTests, coatKeysAreTheTopLevelNamesWithoutScriptedVariables)
{
	std::stringstream input;
	input << "@half = @[1/2]\n";
	input << "  @canton = @[ ( 333 / coa_width ) + 0.001 ]\n";
	input << "BAV = { pattern = \"pattern_solid.dds\" colored_emblem = { texture = \"ce_lozengy_bend.dds\" instance = { scale = { @half 1 } } } }\n";
	input << "BAV_emperor = { pattern = \"pattern_solid.dds\" }\n";
	input << "REPLACE_OR_CREATE:SWE = { pattern = \"pattern_solid.dds\" }\n";

	EXPECT_THAT(EU5::CoatOfArmsManager::readCoatKeys(input), testing::UnorderedElementsAre("BAV", "BAV_emperor", "SWE"));
}

TEST(EU5World_CoatOfArmsManagerTests, vanillaCoatKeysComeFromCoatsAndFlagDefinitions)
{
	const auto eu5FS = commonItems::ModFilesystem("TestFiles/eu5installation/game", {});

	const auto& keys = EU5::CoatOfArmsManager::getVanillaCoatKeys(eu5FS);

	EXPECT_TRUE(keys.contains("BJA"));			  // a coat and a flag definition list
	EXPECT_TRUE(keys.contains("BJA_republic")); // a coat only
	EXPECT_TRUE(keys.contains("DEFAULT"));		  // a flag definition list only
	EXPECT_FALSE(keys.contains("Z00"));
	EXPECT_FALSE(keys.contains("@half"));
}

TEST(EU5World_CoatOfArmsManagerTests, countriesWithAVanillaFlagKeepItOthersTakeTheirCK3Coat)
{
	// k_bjarmaland became BJA, which EU5 has a flag for: whatever CK3 (or a heraldry mod) drew stays home. k_permia became a new tag,
	// EU5 has nothing for it, so its CK3 coat comes along.
	const auto eu5FS = commonItems::ModFilesystem("TestFiles/eu5installation/game", {});
	const auto ck3FS = commonItems::ModFilesystem("TestFiles/ck3installation/game", {});
	const std::map<std::string, std::shared_ptr<EU5::Country>> countries{
		 {"BJA", makeRealmWithCoat("BJA", "k_bjarmaland", "pattern=\"pattern_solid.dds\" colored_emblem={ texture=\"ce_lion.dds\" }")},
		 {"Z00", makeRealmWithCoat("Z00", "k_permia", "pattern=\"pattern_solid.dds\" colored_emblem={ texture=\"ce_lion.dds\" }")}};

	EU5::CoatOfArmsManager coatOfArmsManager;
	coatOfArmsManager.importCoats(countries, {}, ck3FS, eu5FS);

	EXPECT_FALSE(countries.at("BJA")->getDetails().coatOfArms);
	ASSERT_TRUE(countries.at("Z00")->getDetails().coatOfArms);
	EXPECT_THAT(*countries.at("Z00")->getDetails().coatOfArms, testing::HasSubstr("texture = \"ce_lion.dds\""));
	EXPECT_TRUE(coatOfArmsManager.getTexturesToCopy().empty()); // EU5 has both textures.
}

TEST(EU5World_CoatOfArmsManagerTests, dynastiesBringTheirHousesCoats)
{
	// A house without a coat brings none. CK3 textures come along for dynasty coats as for flags.
	const auto eu5FS = commonItems::ModFilesystem("TestFiles/eu5installation/game", {});
	const auto ck3FS = commonItems::ModFilesystem("TestFiles/ck3installation/game", {});
	EU5::Dynasty piast{"ck3_house_7", "ck3_house_7", "gniezno", 7};
	piast.sourceCoat = makeCoat("pattern=\"pattern_solid.dds\" colored_emblem={ texture=\"ce_ck3_only.dds\" }", 7);
	const EU5::Dynasty withoutCoat{"ck3_house_8", "ck3_house_8", "gniezno", 8};

	EU5::CoatOfArmsManager coatOfArmsManager;
	coatOfArmsManager.importCoats({}, {piast, withoutCoat}, ck3FS, eu5FS);

	ASSERT_EQ(1, coatOfArmsManager.getDynastyCoats().size());
	EXPECT_THAT(coatOfArmsManager.getDynastyCoats().at("ck3_house_7"), testing::HasSubstr("texture = \"ce_ck3_only.dds\""));
	EXPECT_THAT(coatOfArmsManager.getTexturesToCopy(),
		 testing::ElementsAre(testing::Pair(std::filesystem::path("main_menu/gfx/coat_of_arms/colored_emblems/ce_ck3_only.dds"), testing::_)));
}

TEST(EU5World_CoatOfArmsManagerTests, aDynastyCoatGoesInTheLargestSquareTheShieldMaskShows)
{
	// EU5 shows a dynasty's 3:2 flag through a shield mask 107 of 192 pixels wide. The CK3 shield goes into the largest square in
	// it; a quarter is square again there, so a CK3 texture inside stays as it was. EU5's own textures, drawn narrowed for the flag,
	// are widened back by half on these squares. A quarter at the top or bottom of the shield reaches on to the flag's edge in its
	// own colour.
	const auto& coat = makeCoat(
		 "pattern=\"pattern_solid.dds\" "
		 "colored_emblem={ texture=\"ce_eagle.dds\" instance={ position={ 0.25 0.4 } scale={ 0.6 0.6 } } } "
		 "colored_emblem={ texture=\"ce_bend.dds\" } "
		 "sub={ pattern=\"pattern_solid.dds\" color1=rgb { 20 62 102 } "
		 "colored_emblem={ texture=\"ce_ck3_star.dds\" instance={ position={ 0.75 0.5 } scale={ 0.5 0.5 } } } "
		 "colored_emblem={ texture=\"ce_eagle.dds\" instance={ position={ 0.25 0.5 } scale={ 0.5 0.5 } } } "
		 "instance={ offset={ 0.5 0 } scale={ 0.5 0.5 } } } "
		 "sub={ pattern=\"pattern_solid.dds\" color1=rgb { 114 33 22 } }",
		 1);

	const auto& body = EU5::CoatOfArmsManager::writeDynastyCoat(*coat, "", {"gfx/coat_of_arms/colored_emblems/ce_ck3_star.dds"});

	EXPECT_THAT(body, testing::HasSubstr("\tinstance = { position = { 0.360677 0.416406 } scale = { 0.501563 0.501563 } }\n"));
	EXPECT_THAT(body, testing::HasSubstr("\tinstance = { scale = { 0.557292 0.835938 } }\n")); // the bend filled the whole shield
	EXPECT_THAT(body, testing::HasSubstr("\tinstance = { position = { 0.75 0.5 } scale = { 0.5 0.5 } }\n"));
	EXPECT_THAT(body, testing::HasSubstr("\tinstance = { position = { 0.25 0.5 } scale = { 0.75 0.5 } }\n"));
	// The margin above and below is 0.08203125 exactly; runtimes round its last printed digit either way.
	EXPECT_THAT(body, testing::HasSubstr("instance = { scale = { 0.278646 0.417969 } offset = { 0.5 0.082031"));
	EXPECT_THAT(body,
		 testing::HasSubstr("sub = {\n\tpattern = \"pattern_solid.dds\"\n\t color1 = rgb { 20 62 102 }\n\tinstance = { offset = { 0.5 0 } scale = { 0.278646 "
								  "0.082031"));
	EXPECT_THAT(body, testing::HasSubstr("instance = { offset = { 0.221354 0.082031")); // the whole shield
	EXPECT_THAT(body, testing::HasSubstr("} scale = { 0.557292 0.835938 } }\n"));
	EXPECT_THAT(body, testing::HasSubstr("\tinstance = { offset = { 0.221354 0.917969 } scale = { 0.557292 0.082031")); // and below it
}
