#include "ReligionMapper/ReligionMapper.h"
#include "gtest/gtest.h"

TEST(Mappers_ReligionMapperTests, UnknownFaithGivesNothing)
{
	std::stringstream input;
	input << "link = { eu5 = catholic ck3 = catholic }";
	mappers::ReligionMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_FALSE(mapper.getEU5Religion("insular_celtic"));
	EXPECT_FALSE(mapper.getEU5School("insular_celtic"));
}

TEST(Mappers_ReligionMapperTests, FaithsAndRitesCanBeMapped)
{
	std::stringstream input;
	input << "link = { eu5 = catholic ck3 = catholic ck3 = rite_latin }\n";
	input << "link = { eu5 = sunni ck3 = ashari school = hanafi_school }";
	mappers::ReligionMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("catholic", mapper.getEU5Religion("catholic"));
	EXPECT_EQ("catholic", mapper.getEU5Religion("rite_latin"));
	EXPECT_FALSE(mapper.getEU5School("catholic"));
	EXPECT_EQ("sunni", mapper.getEU5Religion("ashari"));
	EXPECT_EQ("hanafi_school", mapper.getEU5School("ashari"));
}

TEST(Mappers_ReligionMapperTests, ReligiousHeadGoesFirst)
{
	std::stringstream input;
	input << "link = { eu5 = catholic religious_head = k_papal_state }\n";
	input << "link = { eu5 = lollard ck3 = lollard }";
	mappers::ReligionMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("catholic", mapper.getEU5Religion("lollard", "k_papal_state"));
	EXPECT_EQ("lollard", mapper.getEU5Religion("lollard", "d_canterbury"));
	EXPECT_EQ("lollard", mapper.getEU5Religion("lollard"));
	EXPECT_FALSE(mapper.getEU5Religion("custom_faith_1", "d_some_head"));
}

TEST(Mappers_ReligionMapperTests, CustomFaithsAreNotFoldedIntoAnything)
{
	// Flookie's bug: a heresy or custom faith must not come back as its parent's EU5 religion. The mapper has no parent
	// lookups at all; it says "no idea" and the caller generates a religion.
	std::stringstream input;
	input << "link = { eu5 = catholic ck3 = catholic }\n";
	input << "link = { eu5 = orthodox ck3 = orthodox }";
	mappers::ReligionMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_FALSE(mapper.getEU5Religion("insular_celtic"));
	EXPECT_FALSE(mapper.getEU5Religion("iconoclast"));
}

TEST(Mappers_ReligionMapperTests, FirstLinkWins)
{
	std::stringstream input;
	input << "link = { eu5 = catholic ck3 = catholic }\n";
	input << "link = { eu5 = orthodox ck3 = catholic }";
	mappers::ReligionMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("catholic", mapper.getEU5Religion("catholic"));
}
