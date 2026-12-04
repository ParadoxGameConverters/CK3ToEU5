#include "TraitMapper/TraitMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
#include <gmock/gmock-more-matchers.h>

using testing::ElementsAre;
using testing::IsEmpty;

namespace
{
std::stringstream getRules()
{
	std::stringstream input;
	input << "ruler = {\n";
	input << "	just = { just = 3 pensive = 1 arbitrary = -99 }\n";
	input << "	calm = { patient = 3 calm = 3 impatient = -99 }\n";
	input << "	careful = { patient = 1 shy = 3 }\n";
	input << "	cruel = { sadistic = 3 compassionate = -2 }\n";
	input << "}\n";
	input << "health = {\n";
	input << "	blind = { blind = 1 }\n";
	input << "	maimed = { maimed = 1 one_legged = 1 }\n";
	input << "}\n";
	return input;
}
} // namespace

TEST(Mappers_TraitMapperTests, UnknownCategoryOrTraitsGiveNothing)
{
	auto input = getRules();
	mappers::TraitMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_THAT(mapper.getEU5Traits("general", {"just"}), IsEmpty());
	EXPECT_THAT(mapper.getEU5Traits("ruler", {"gluttonous"}), IsEmpty());
	EXPECT_THAT(mapper.getEU5Traits("ruler", {}), IsEmpty());
}

TEST(Mappers_TraitMapperTests, HighestScoresComeFirst)
{
	auto input = getRules();
	mappers::TraitMapper mapper;
	mapper.loadMappingRules(input);

	// just 3 + 1 = 4, calm 3, careful 1
	EXPECT_THAT(mapper.getEU5Traits("ruler", {"just", "pensive", "patient"}), ElementsAre("just", "calm", "careful"));
}

TEST(Mappers_TraitMapperTests, TiesGoAlphabetically)
{
	auto input = getRules();
	mappers::TraitMapper mapper;
	mapper.loadMappingRules(input);

	// calm 3, careful 3, just 3
	EXPECT_THAT(mapper.getEU5Traits("ruler", {"calm", "shy", "just"}), ElementsAre("calm", "careful", "just"));
}

TEST(Mappers_TraitMapperTests, MaxTraitsCapsTheResult)
{
	auto input = getRules();
	mappers::TraitMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_THAT(mapper.getEU5Traits("ruler", {"just", "pensive", "patient"}, 2), ElementsAre("just", "calm"));
	EXPECT_THAT(mapper.getEU5Traits("ruler", {"just", "pensive", "patient"}, 0), ElementsAre("just", "calm", "careful"));
}

TEST(Mappers_TraitMapperTests, VetoesAndNonPositiveScoresDrop)
{
	auto input = getRules();
	mappers::TraitMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_THAT(mapper.getEU5Traits("ruler", {"just", "pensive", "arbitrary"}), IsEmpty());			// vetoed
	EXPECT_THAT(mapper.getEU5Traits("ruler", {"patient", "impatient"}), ElementsAre("careful"));		// calm vetoed, careful 1
	EXPECT_THAT(mapper.getEU5Traits("ruler", {"compassionate"}), IsEmpty());								// -2 isn't a veto, but isn't positive either
	EXPECT_THAT(mapper.getEU5Traits("ruler", {"sadistic", "compassionate"}), ElementsAre("cruel")); // 3 - 2 = 1
}

TEST(Mappers_TraitMapperTests, CategoriesAreSeparate)
{
	auto input = getRules();
	mappers::TraitMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_THAT(mapper.getEU5Traits("health", {"blind", "one_legged", "just"}), ElementsAre("blind", "maimed"));
	EXPECT_EQ(2, mapper.getCategories().size());
}

TEST(Mappers_TraitMapperTests, BadWeightsAreSkipped)
{
	std::stringstream input;
	input << "ruler = { just = { just = lots pensive = 1 } }";
	mappers::TraitMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_THAT(mapper.getEU5Traits("ruler", {"just"}), IsEmpty());
	EXPECT_THAT(mapper.getEU5Traits("ruler", {"pensive"}), ElementsAre("just"));
}
