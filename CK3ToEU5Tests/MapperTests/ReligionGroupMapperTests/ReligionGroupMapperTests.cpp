#include "ReligionGroupMapper/ReligionGroupMapper.h"
#include "gtest/gtest.h"

TEST(Mappers_ReligionGroupMapperTests, UnknownReligionGivesNothing)
{
	std::stringstream input;
	input << "link = { eu5 = christian ck3 = christianity_religion }";
	mappers::ReligionGroupMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_FALSE(mapper.getEU5ReligionGroup("islam_religion"));
	EXPECT_FALSE(mapper.getEU5ReligionGroup("islam_religion", "rf_abrahamic"));
}

TEST(Mappers_ReligionGroupMapperTests, ReligionGoesBeforeFamily)
{
	std::stringstream input;
	input << "link = { eu5 = muslim ck3 = rf_abrahamic }\n";
	input << "link = { eu5 = christian ck3 = christianity_religion }";
	mappers::ReligionGroupMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("christian", mapper.getEU5ReligionGroup("christianity_religion", "rf_abrahamic"));
	EXPECT_EQ("muslim", mapper.getEU5ReligionGroup("islam_religion", "rf_abrahamic"));
	EXPECT_EQ("muslim", mapper.getEU5ReligionGroup("rf_abrahamic"));
}

TEST(Mappers_ReligionGroupMapperTests, FirstLinkWins)
{
	std::stringstream input;
	input << "link = { eu5 = christian ck3 = christianity_religion }\n";
	input << "link = { eu5 = muslim ck3 = christianity_religion }";
	mappers::ReligionGroupMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("christian", mapper.getEU5ReligionGroup("christianity_religion"));
}
