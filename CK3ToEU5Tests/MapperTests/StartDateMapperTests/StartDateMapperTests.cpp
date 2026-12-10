#include "StartDateMapper/StartDateMapper.h"
#include "gtest/gtest.h"

TEST(Mappers_StartDateMapperTests, DateDefaultsToEU5Start)
{
	const mappers::StartDateMapper mapper;

	EXPECT_EQ(date(1337, 4, 1), mapper.getStartDate());
}

TEST(Mappers_StartDateMapperTests, DateCanBeSet)
{
	std::stringstream input;
	input << "year = 1444\n";
	input << "month = 11\n";
	input << "day = 11\n";
	mappers::StartDateMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ(date(1444, 11, 11), mapper.getStartDate());
}

TEST(Mappers_StartDateMapperTests, LimitsAreInclusive)
{
	std::stringstream input;
	input << "year = 1337 month = 4 day = 1";
	mappers::StartDateMapper mapper;
	mapper.loadMappingRules(input);

	std::stringstream input2;
	input2 << "year = 1836 month = 12 day = 31";
	mappers::StartDateMapper mapper2;
	mapper2.loadMappingRules(input2);

	EXPECT_EQ(date(1337, 4, 1), mapper.getStartDate());
	EXPECT_EQ(date(1836, 12, 31), mapper2.getStartDate());
}

TEST(Mappers_StartDateMapperTests, DatesOutsideEU5FallBack)
{
	std::stringstream input;
	input << "year = 1337 month = 3 day = 31";
	mappers::StartDateMapper mapper;
	mapper.loadMappingRules(input);

	std::stringstream input2;
	input2 << "year = 1837 month = 1 day = 1";
	mappers::StartDateMapper mapper2;
	mapper2.loadMappingRules(input2);

	EXPECT_EQ(date(1337, 4, 1), mapper.getStartDate());
	EXPECT_EQ(date(1337, 4, 1), mapper2.getStartDate());
}

TEST(Mappers_StartDateMapperTests, ImpossibleDatesFallBack)
{
	std::stringstream input;
	input << "year = 1444 month = 2 day = 29"; // no leap years
	mappers::StartDateMapper mapper;
	mapper.loadMappingRules(input);

	std::stringstream input2;
	input2 << "year = 1444 month = 4 day = 31";
	mappers::StartDateMapper mapper2;
	mapper2.loadMappingRules(input2);

	std::stringstream input3;
	input3 << "year = 1444 month = 13 day = 1";
	mappers::StartDateMapper mapper3;
	mapper3.loadMappingRules(input3);

	std::stringstream input4;
	input4 << "year = 1444";
	mappers::StartDateMapper mapper4;
	mapper4.loadMappingRules(input4);

	EXPECT_EQ(date(1337, 4, 1), mapper.getStartDate());
	EXPECT_EQ(date(1337, 4, 1), mapper2.getStartDate());
	EXPECT_EQ(date(1337, 4, 1), mapper3.getStartDate());
	EXPECT_EQ(date(1337, 4, 1), mapper4.getStartDate());
}

TEST(Mappers_StartDateMapperTests, CrusaderUniversalisKeepsTheSavesDateEvenBefore1337)
{
	EXPECT_EQ(date(868, 3, 2), mappers::StartDateMapper::startOnSaveDate(date(868, 3, 2)));
	EXPECT_EQ(date(1326, 1, 12), mappers::StartDateMapper::startOnSaveDate(date(1326, 1, 12)));
	EXPECT_EQ(date(1363, 1, 1), mappers::StartDateMapper::startOnSaveDate(date(1363, 1, 1)));
	EXPECT_EQ(date(1836, 12, 31), mappers::StartDateMapper::startOnSaveDate(date(1836, 12, 31)));
}

TEST(Mappers_StartDateMapperTests, CrusaderUniversalisPastEU5sEndStartsOn1337)
{
	EXPECT_EQ(date(1337, 4, 1), mappers::StartDateMapper::startOnSaveDate(date(1837, 1, 1)));
}
