#include "outCultures/outCultures.h"
#include "gtest/gtest.h"
#include <algorithm>
#include <gmock/gmock-matchers.h>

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

TEST(Output_CulturesTests, newReligionIsWrittenWhole)
{
	EU5::NewReligion religion;
	religion.key = "ck3_iconoclast";
	religion.group = "christian";
	religion.color = commonItems::Color(std::array{10, 20, 30});
	religion.language = "church_dialect";
	religion.tags = {"catholic_gfx", "christian_gfx"};

	std::stringstream output;
	OUT::outReligion(output, religion);

	EXPECT_EQ("ck3_iconoclast = {\n\tcolor = rgb { 10 20 30 }\n\tgroup = christian\n\tlanguage = church_dialect\n\ttags = { catholic_gfx christian_gfx }\n}\n",
		 output.str());
}

TEST(Output_CulturesTests, aGrouplessCultureWritesNoGroups)
{
	EU5::NewCulture culture;
	culture.key = "ck3_dalmatian";
	culture.language = "albanian_language";

	std::stringstream output;
	OUT::outCulture(output, culture);

	EXPECT_EQ("ck3_dalmatian = {\n\tlanguage = albanian_language\n}\n", output.str());
}

TEST(Output_CulturesTests, aLanguageIsWrittenWholeWithItsNewDialects)
{
	std::stringstream withDialects("= { family = romance_language_family male_names = { name_john } dialects = { picard_dialect = { } } }");
	const EU5::VanillaBlock french(withDialects);
	std::stringstream withoutDialects("= { family = turkic_language_family }");
	const EU5::VanillaBlock turkic(withoutDialects);
	const EU5::NewDialect walloon{"ck3_walloon_dialect", "french_language", {"Baudouin", "Jean Pierre"}, {"Ide"}};

	std::stringstream frenchOutput;
	OUT::outLanguage(frenchOutput, "french_language", french, {walloon});
	const auto& text = frenchOutput.str();
	EXPECT_THAT(text, testing::StartsWith("french_language = {\n\tfamily = romance_language_family\n"));
	EXPECT_THAT(text, testing::HasSubstr("name_john"));
	EXPECT_THAT(text, testing::HasSubstr("picard_dialect"));
	EXPECT_THAT(text, testing::HasSubstr("\t\tck3_walloon_dialect = {\n\t\t\tmale_names = { Baudouin \"Jean Pierre\" }\n\t\t\tfemale_names = { Ide }\n\t\t}\n"));
	EXPECT_EQ(std::ranges::count(text, '{'), std::ranges::count(text, '}'));
	EXPECT_EQ(text.find("dialects"), text.rfind("dialects")); // One dialects block.

	std::stringstream turkicOutput;
	OUT::outLanguage(turkicOutput, "turkic_language", turkic, {walloon});
	// Its first dialects: the language stands in for itself, or vanilla's cultures that speak it lose it.
	EXPECT_THAT(turkicOutput.str(),
		 testing::HasSubstr("\tfamily = turkic_language_family\n\tdialects = {\n\t\tturkic_language = { default = yes }\n\t\tck3_walloon_dialect = {\n"));
	EXPECT_THAT(frenchOutput.str(), testing::Not(testing::HasSubstr("default"))); // Vanilla's dialects already have it their way.
	EXPECT_THAT(turkicOutput.str(), testing::EndsWith("\t\t}\n\t}\n}\n"));

	// A language of the same file that gains nothing is written as vanilla had it.
	std::stringstream untouchedOutput;
	OUT::outLanguage(untouchedOutput, "turkic_language", turkic, {});
	EXPECT_EQ("turkic_language = {\n\tfamily = turkic_language_family\n}\n", untouchedOutput.str());
}
