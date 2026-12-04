#include "VanillaSetupLoader/VanillaCountry.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(EU5World_VanillaCountryTests, primitivesDefaultToBlank)
{
	std::stringstream input;
	const EU5::VanillaCountry country(input);

	EXPECT_TRUE(country.getItems().empty());
	EXPECT_TRUE(country.getLocations().empty());
	EXPECT_TRUE(country.getCapital().empty());
	EXPECT_TRUE(country.getRuler().empty());
	EXPECT_FALSE(country.hasLocations());
}

TEST(EU5World_VanillaCountryTests, locationsCapitalAndRulerAreUnderstoodTheRestIsKeptVerbatim)
{
	std::stringstream input;
	input << "own_control_core = { stockholm norrtalje\n";
	input << "\t# Gotland\n";
	input << "\tvisby }\n";
	input << "own_control_colony = { asele }\n";
	input << "include = \"catholic_monarchy\"\n";
	input << "government = { type = monarchy ruler = swe_magnus_eriksson ruler_term = { character = swe_erik_vii start_date = 970.1.1 } }\n";
	input << "capital = stockholm\n";
	input << "include = \"expl_scandinavia\"\n"; // Twice the same key, both must survive.
	const EU5::VanillaCountry country(input);

	EXPECT_THAT(country.getLocations(), testing::UnorderedElementsAre("stockholm", "norrtalje", "visby", "asele"));
	EXPECT_EQ("stockholm", country.getCapital());
	EXPECT_EQ("swe_magnus_eriksson", country.getRuler());
	ASSERT_EQ(4, country.getItems().size()); // Location lists are not items, we write those ourselves.
	EXPECT_EQ("include", country.getItems()[0].first);
	EXPECT_EQ("= \"catholic_monarchy\"", country.getItems()[0].second);
	EXPECT_EQ("government", country.getItems()[1].first);
	EXPECT_EQ("include", country.getItems()[3].first);
	EXPECT_EQ("= \"expl_scandinavia\"", country.getItems()[3].second);
}

TEST(EU5World_VanillaCountryTests, removedLocationsLeaveAllListsAndTakeTheCapitalWithThem)
{
	std::stringstream input;
	input << "own_control_core = { stockholm norrtalje }\n";
	input << "our_cores_conquered_by_others = { stockholm }\n";
	input << "own_control_colony = { asele }\n";
	input << "capital = stockholm\n";
	EU5::VanillaCountry country(input);

	country.removeLocations({"stockholm"});

	EXPECT_THAT(country.getLocations(), testing::UnorderedElementsAre("norrtalje", "asele"));
	EXPECT_EQ("norrtalje", country.getCapital()); // first owned location left standing
	EXPECT_TRUE(country.hasLocations());
}

TEST(EU5World_VanillaCountryTests, countryLosingEverythingHasNoLocationsAndNoCapital)
{
	std::stringstream input;
	input << "type = pop\n";
	input << "add_pops_from_locations = { lebesby kirkenes }\n"; // pop countries live in other people's land
	EU5::VanillaCountry country(input);

	EXPECT_THAT(country.getLocations(), testing::UnorderedElementsAre("lebesby", "kirkenes"));

	country.removeLocations({"lebesby", "kirkenes"});

	EXPECT_FALSE(country.hasLocations());
	EXPECT_TRUE(country.getCapital().empty());
}
