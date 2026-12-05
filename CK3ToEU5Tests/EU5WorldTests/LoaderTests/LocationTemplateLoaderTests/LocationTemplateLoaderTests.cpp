#include "LocationTemplateLoader/LocationTemplateLoader.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
#include <sstream>

TEST(EU5World_LocationTemplateLoaderTests, locationsKnowTheirLayOfTheLand)
{
	std::stringstream input;
	input << "stockholm = { topography = flatland vegetation = grasslands climate = continental religion = catholic culture = swedish raw_material = clay ";
	input << "natural_harbor_suitability = 0.75}\n";
	input << "baltic_sea = { topography = ocean }\n";
	EU5::LocationTemplateLoader templates;
	templates.loadLocationTemplates(input);

	ASSERT_TRUE(templates.getTraits("stockholm"));
	EXPECT_THAT(*templates.getTraits("stockholm"),
		 testing::UnorderedElementsAre(testing::Pair("topography", "flatland"),
			  testing::Pair("vegetation", "grasslands"),
			  testing::Pair("climate", "continental"),
			  testing::Pair("raw_material", "clay")));
	EXPECT_THAT(*templates.getTraits("baltic_sea"), testing::ElementsAre(testing::Pair("topography", "ocean")));
	EXPECT_FALSE(templates.getTraits("atlantis"));
}
