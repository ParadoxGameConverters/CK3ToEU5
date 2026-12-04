#include "DevWeightsMapper/DevWeightsMapper.h"
#include "gtest/gtest.h"

TEST(Mappers_DevWeightsMapperTests, WeightsDefaultToTheShippedValues)
{
	const mappers::DevWeightsMapper mapper;

	EXPECT_DOUBLE_EQ(8, mapper.getDevFromHolding());
	EXPECT_DOUBLE_EQ(4, mapper.getDevFromSize());
	EXPECT_DOUBLE_EQ(0.5, mapper.getDevFromBuilding());
	EXPECT_DOUBLE_EQ(0.1, mapper.getDevFromProsperity());
}

TEST(Mappers_DevWeightsMapperTests, WeightsCanBeLoaded)
{
	std::stringstream input;
	input << "dev_from_holding = 3\n";
	input << "dev_from_size = 2.5\n";
	input << "dev_from_building = 0.25\n";
	input << "dev_from_prosperity = 0.2\n";
	mappers::DevWeightsMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_DOUBLE_EQ(3, mapper.getDevFromHolding());
	EXPECT_DOUBLE_EQ(2.5, mapper.getDevFromSize());
	EXPECT_DOUBLE_EQ(0.25, mapper.getDevFromBuilding());
	EXPECT_DOUBLE_EQ(0.2, mapper.getDevFromProsperity());
}

TEST(Mappers_DevWeightsMapperTests, BaronyDevelopmentFollowsTheFormula)
{
	const mappers::DevWeightsMapper mapper;

	EXPECT_DOUBLE_EQ(19.5, mapper.getBaronyDevelopment(2, 15)); // the file's own example
	EXPECT_DOUBLE_EQ(8, mapper.getBaronyDevelopment(1, 0));
	EXPECT_DOUBLE_EQ(8, mapper.getBaronyDevelopment(0, -5)); // broken input is clamped
}
