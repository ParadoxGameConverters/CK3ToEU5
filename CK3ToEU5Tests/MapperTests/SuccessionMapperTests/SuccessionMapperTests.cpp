#include "SuccessionMapper/SuccessionMapper.h"
#include "gtest/gtest.h"

TEST(Mappers_SuccessionMapperTests, UnknownLawGivesNothing)
{
	std::stringstream input;
	input << "link = { eu5 = partition_inheritance ck3 = partition_succession_law }";
	mappers::SuccessionMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_FALSE(mapper.getHeirSelection("single_heir_succession_law", "male_only_law"));
}

TEST(Mappers_SuccessionMapperTests, LawWithoutGenderMatchesAnyGender)
{
	std::stringstream input;
	input << "link = { eu5 = partition_inheritance ck3 = partition_succession_law ck3 = high_partition_succession_law }";
	mappers::SuccessionMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("partition_inheritance", mapper.getHeirSelection("partition_succession_law", "male_only_law"));
	EXPECT_EQ("partition_inheritance", mapper.getHeirSelection("high_partition_succession_law"));
}

TEST(Mappers_SuccessionMapperTests, GenderLinksNeedTheirGender)
{
	std::stringstream input;
	input << "link = { eu5 = salic_law ck3 = single_heir_succession_law gender = male_only_law }\n";
	input << "link = { eu5 = semi_salic_law ck3 = single_heir_succession_law gender = male_preference_law }\n";
	input << "link = { eu5 = cognatic_primogeniture ck3 = single_heir_succession_law }";
	mappers::SuccessionMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("salic_law", mapper.getHeirSelection("single_heir_succession_law", "male_only_law"));
	EXPECT_EQ("semi_salic_law", mapper.getHeirSelection("single_heir_succession_law", "male_preference_law"));
	EXPECT_EQ("cognatic_primogeniture", mapper.getHeirSelection("single_heir_succession_law", "equal_law"));
	EXPECT_EQ("cognatic_primogeniture", mapper.getHeirSelection("single_heir_succession_law"));
}

TEST(Mappers_SuccessionMapperTests, FirstMatchWinsAndBrokenLinksAreSkipped)
{
	std::stringstream input;
	input << "link = { eu5 = salic_law }\n";
	input << "link = { ck3 = single_heir_succession_law }\n";
	input << "link = { eu5 = cognatic_primogeniture ck3 = single_heir_succession_law }\n";
	input << "link = { eu5 = salic_law ck3 = single_heir_succession_law }";
	mappers::SuccessionMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ(2, mapper.getMappings().size());
	EXPECT_EQ("cognatic_primogeniture", mapper.getHeirSelection("single_heir_succession_law", "male_only_law"));
}
