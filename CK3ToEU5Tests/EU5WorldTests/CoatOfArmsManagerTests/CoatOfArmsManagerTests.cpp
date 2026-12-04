#include "CoatOfArmsManager/CK3CoatOfArms.h"
#include "CoatOfArmsManager/CoatOfArmsManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
std::shared_ptr<CK3::CoatOfArms> makeCoat(const std::string& definition, const long long id)
{
	std::stringstream input(definition);
	return std::make_shared<CK3::CoatOfArms>(input, id, commonItems::Color::Factory());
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
