#include "outCultures/outCultures.h"
#include "gtest/gtest.h"

TEST(Output_CulturesTests, newCultureIsWrittenWhole)
{
	EU5::NewCulture culture;
	culture.key = "ck3_walloon";
	culture.language = "french_language";
	culture.color = commonItems::Color(std::array{10, 20, 30});
	culture.tags = {"european_gfx", "french_gfx"};
	culture.cultureGroups = {"french_group", "latin_group"};

	std::stringstream output;
	OUT::outCulture(output, culture);

	std::stringstream expected;
	expected << "ck3_walloon = {\n";
	expected << "\tlanguage = french_language\n";
	expected << "\tcolor = rgb { 10 20 30 }\n";
	expected << "\ttags = { european_gfx french_gfx }\n";
	expected << "\tculture_groups = {\n";
	expected << "\t\tfrench_group\n";
	expected << "\t\tlatin_group\n";
	expected << "\t}\n";
	expected << "}\n";
	EXPECT_EQ(expected.str(), output.str());
}
