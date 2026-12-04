#include "LocationRankMapper/LocationRankMapper.h"
#include "gtest/gtest.h"

namespace
{
std::stringstream getRules()
{
	std::stringstream input;
	input << "link = { eu5 = city capital = yes min_buildings = 20 }\n";
	input << "link = { eu5 = city ck3 = city_holding min_buildings = 30 }\n";
	input << "link = { eu5 = town capital = yes }\n";
	input << "link = { eu5 = town ck3 = city_holding min_buildings = 12 }\n";
	input << "link = { eu5 = town ck3 = church_holding ck3 = temple_citadel_holding min_buildings = 20 }\n";
	input << "link = { eu5 = rural_settlement }";
	return input;
}
} // namespace

TEST(Mappers_LocationRankMapperTests, NoRulesGiveNothing)
{
	std::stringstream input;
	mappers::LocationRankMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_FALSE(mapper.getEU5LocationRank("castle_holding", 50, true));
}

TEST(Mappers_LocationRankMapperTests, CapitalsGetTheirOwnRules)
{
	auto input = getRules();
	mappers::LocationRankMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("city", mapper.getEU5LocationRank("castle_holding", 20, true));
	EXPECT_EQ("town", mapper.getEU5LocationRank("castle_holding", 19, true));
	EXPECT_EQ("rural_settlement", mapper.getEU5LocationRank("castle_holding", 20, false));
}

TEST(Mappers_LocationRankMapperTests, HoldingsAndBuildingsDecide)
{
	auto input = getRules();
	mappers::LocationRankMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("city", mapper.getEU5LocationRank("city_holding", 30, false));
	EXPECT_EQ("town", mapper.getEU5LocationRank("city_holding", 29, false));
	EXPECT_EQ("town", mapper.getEU5LocationRank("city_holding", 12, false));
	EXPECT_EQ("rural_settlement", mapper.getEU5LocationRank("city_holding", 11, false));
	EXPECT_EQ("town", mapper.getEU5LocationRank("temple_citadel_holding", 20, false));
	EXPECT_EQ("rural_settlement", mapper.getEU5LocationRank("tribal_holding", 100, false));
	EXPECT_EQ("rural_settlement", mapper.getEU5LocationRank("", 0, false));
}

TEST(Mappers_LocationRankMapperTests, LinksWithoutRankAreSkipped)
{
	std::stringstream input;
	input << "link = { ck3 = city_holding }\n";
	input << "link = { eu5 = town }";
	mappers::LocationRankMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ(1, mapper.getMappings().size());
	EXPECT_EQ("town", mapper.getEU5LocationRank("castle_holding", 0, false));
}

TEST(Mappers_LocationRankMapperTests, ProsperityCanBeRequired)
{
	std::stringstream input;
	input << "link = { eu5 = city ck3 = city_holding min_buildings = 20 min_prosperity = 60 }\n";
	input << "link = { eu5 = town ck3 = city_holding min_buildings = 20 }\n";
	mappers::LocationRankMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("city", mapper.getEU5LocationRank("city_holding", 20, false, 60));
	EXPECT_EQ("town", mapper.getEU5LocationRank("city_holding", 20, false, 59));
	EXPECT_EQ("town", mapper.getEU5LocationRank("city_holding", 20, false)); // no county, no prosperity
}
