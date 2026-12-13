#include "GovernmentMapper/GovernmentMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
#include <gmock/gmock-more-matchers.h>

using testing::ElementsAre;
using testing::IsEmpty;

TEST(Mappers_GovernmentMapperTests, UnknownGovernmentGivesNothing)
{
	std::stringstream input;
	input << "link = { eu5 = monarchy ck3 = feudal_government }";
	mappers::GovernmentMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_FALSE(mapper.matchGovernment("mystery_government"));
	EXPECT_FALSE(mapper.getEU5GovernmentType("mystery_government"));
}

TEST(Mappers_GovernmentMapperTests, GovernmentCanBeMatched)
{
	std::stringstream input;
	input << "link = { eu5 = monarchy ck3 = feudal_government ck3 = clan_government reform = feudal_nobility heir_selection = cognatic_primogeniture }\n";
	input << "link = { eu5 = republic ck3 = merchant_government reform = merchant_republic heir_selection = oligarchic_elective }";
	mappers::GovernmentMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("monarchy", mapper.getEU5GovernmentType("clan_government"));
	const auto match = mapper.matchGovernment("merchant_government", "d_venice");
	ASSERT_TRUE(match);
	EXPECT_EQ("republic", match->getEU5GovernmentType());
	EXPECT_THAT(match->getReforms(), ElementsAre("merchant_republic"));
	EXPECT_EQ("oligarchic_elective", match->getHeirSelection());
}

TEST(Mappers_GovernmentMapperTests, ReformsAndHeirSelectionAreOptional)
{
	std::stringstream input;
	input << "link = { eu5 = tribe ck3 = tribal_government }";
	mappers::GovernmentMapper mapper;
	mapper.loadMappingRules(input);

	const auto match = mapper.matchGovernment("tribal_government");
	ASSERT_TRUE(match);
	EXPECT_THAT(match->getReforms(), IsEmpty());
	EXPECT_FALSE(match->getHeirSelection());
}

TEST(Mappers_GovernmentMapperTests, ReformsKeepFileOrderWithoutDuplicates)
{
	std::stringstream input;
	input << "link = { eu5 = monarchy ck3 = feudal_government reform = b_reform reform = a_reform reform = b_reform }";
	mappers::GovernmentMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_THAT(mapper.matchGovernment("feudal_government")->getReforms(), ElementsAre("b_reform", "a_reform"));
}

TEST(Mappers_GovernmentMapperTests, TitleLinksGoFirstWhereverTheyAre)
{
	std::stringstream input;
	input << "link = { eu5 = monarchy ck3 = theocracy_government }\n";
	input << "link = { ck3title = k_papal_state eu5 = theocracy heir_selection = papal_election }";
	mappers::GovernmentMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("theocracy", mapper.getEU5GovernmentType("theocracy_government", "k_papal_state"));
	EXPECT_EQ("theocracy", mapper.getEU5GovernmentType("feudal_government", "k_papal_state")); // title link with no ck3 takes any
	EXPECT_EQ("monarchy", mapper.getEU5GovernmentType("theocracy_government", "d_rome"));
	EXPECT_EQ("monarchy", mapper.getEU5GovernmentType("theocracy_government"));
}

TEST(Mappers_GovernmentMapperTests, TitleLinkWithGovernmentsNeedsThem)
{
	std::stringstream input;
	input << "link = { ck3title = e_japan ck3 = japan_feudal_government eu5 = monarchy reform = shogunate }\n";
	input << "link = { eu5 = monarchy ck3 = japan_feudal_government reform = daimyo }\n";
	input << "link = { eu5 = monarchy ck3 = japan_administrative_government }";
	mappers::GovernmentMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_THAT(mapper.matchGovernment("japan_feudal_government", "e_japan")->getReforms(), ElementsAre("shogunate"));
	EXPECT_THAT(mapper.matchGovernment("japan_administrative_government", "e_japan")->getReforms(), IsEmpty());
	EXPECT_THAT(mapper.matchGovernment("japan_feudal_government", "k_yamato")->getReforms(), ElementsAre("daimyo"));
}

TEST(Mappers_GovernmentMapperTests, BrokenLinksAreSkippedAndFirstMatchWins)
{
	std::stringstream input;
	input << "link = { ck3 = feudal_government }\n";
	input << "link = { eu5 = monarchy }\n";
	input << "link = { eu5 = monarchy ck3 = feudal_government }\n";
	input << "link = { eu5 = republic ck3 = feudal_government }";
	mappers::GovernmentMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ(2, mapper.getMappings().size());
	EXPECT_EQ("monarchy", mapper.getEU5GovernmentType("feudal_government"));
}

TEST(Mappers_GovernmentMapperTests, ThePopeGetsLawsNobodyElseHas)
{
	std::stringstream input;
	input << "link = { ck3title = k_papal_state eu5 = theocracy reform = papacy_reform laws = { theocratic_leadership = the_papacy } }\n";
	input << "link = { eu5 = theocracy ck3 = theocracy_government }";
	mappers::GovernmentMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_THAT(mapper.matchGovernment("theocracy_government", "k_papal_state")->getLaws(),
		 testing::ElementsAre(testing::Pair("theocratic_leadership", "the_papacy")));
	EXPECT_THAT(mapper.matchGovernment("theocracy_government", "d_rome")->getLaws(), IsEmpty());
}
