#include "BuildingMapper/BuildingMapper.h"
#include "gtest/gtest.h"

TEST(Mappers_BuildingMapperTests, UnknownBuildingGivesNothing)
{
	std::stringstream input;
	input << "link = { eu5 = barracks ck3 = castle_training_grounds }";
	mappers::BuildingMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_FALSE(mapper.getEU5Building("hunting_grounds_2"));
	EXPECT_FALSE(mapper.getEU5Building(""));
}

TEST(Mappers_BuildingMapperTests, LevelIsCutOffBeforeMatching)
{
	std::stringstream input;
	input << "link = { eu5 = barracks ck3 = castle_training_grounds }";
	mappers::BuildingMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("barracks", mapper.getEU5Building("castle_training_grounds_1"));
	EXPECT_EQ("barracks", mapper.getEU5Building("castle_training_grounds_08"));
	EXPECT_EQ("barracks", mapper.getEU5Building("castle_training_grounds"));
}

TEST(Mappers_BuildingMapperTests, MinLevelFallsThroughToTheNextLink)
{
	std::stringstream input;
	input << "link = { eu5 = castle ck3 = walls min_level = 3 }\n";
	input << "link = { eu5 = none ck3 = walls }";
	mappers::BuildingMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("castle", mapper.getEU5Building("walls_3"));
	EXPECT_EQ("castle", mapper.getEU5Building("walls_4"));
	EXPECT_FALSE(mapper.getEU5Building("walls_2"));
}

TEST(Mappers_BuildingMapperTests, NoneStopsTheSearch)
{
	std::stringstream input;
	input << "link = { eu5 = none ck3 = castle }\n";
	input << "link = { eu5 = fortress ck3 = castle }";
	mappers::BuildingMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_FALSE(mapper.getEU5Building("castle_01"));
}

TEST(Mappers_BuildingMapperTests, WildcardsMatchAndFirstMatchWins)
{
	std::stringstream input;
	input << "link = { eu5 = shipyard ck3 = trade_shipyard }\n";
	input << "link = { eu5 = marketplace ck3 = trade_* }\n";
	input << "link = { eu5 = madrasa ck3 = holy_site_*mosque* }\n";
	input << "link = { eu5 = temple ck3 = holy_site_* }\n";
	input << "link = { eu5 = none ck3 = * }";
	mappers::BuildingMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("shipyard", mapper.getEU5Building("trade_shipyard_2"));
	EXPECT_EQ("marketplace", mapper.getEU5Building("trade_port_3"));
	EXPECT_EQ("madrasa", mapper.getEU5Building("holy_site_great_mosque_of_mecca_01"));
	EXPECT_EQ("madrasa", mapper.getEU5Building("holy_site_mosque"));
	EXPECT_EQ("temple", mapper.getEU5Building("holy_site_other_temple_01"));
	EXPECT_FALSE(mapper.getEU5Building("hunting_grounds_2"));
}

TEST(Mappers_BuildingMapperTests, FullNameIsTriedWhenTheFamilyMisses)
{
	std::stringstream input;
	input << "link = { eu5 = stockade ck3 = walls_01_tribal }\n";
	input << "link = { eu5 = fortress ck3 = the_great_wall_01 }";
	mappers::BuildingMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("stockade", mapper.getEU5Building("walls_01_tribal"));
	EXPECT_EQ("fortress", mapper.getEU5Building("the_great_wall_01"));
}

TEST(Mappers_BuildingMapperTests, LevelsCanBeSplit)
{
	EXPECT_EQ(std::make_pair(std::string("castle_training_grounds"), 3), mappers::BuildingMapper::splitLevel("castle_training_grounds_3"));
	EXPECT_EQ(std::make_pair(std::string("castle"), 1), mappers::BuildingMapper::splitLevel("castle_01"));
	EXPECT_EQ(std::make_pair(std::string("walls_01_tribal"), 1), mappers::BuildingMapper::splitLevel("walls_01_tribal"));
	EXPECT_EQ(std::make_pair(std::string("notre_dame"), 1), mappers::BuildingMapper::splitLevel("notre_dame"));
	EXPECT_EQ(std::make_pair(std::string("odd_"), 1), mappers::BuildingMapper::splitLevel("odd_"));
	EXPECT_EQ(std::make_pair(std::string("_5"), 1), mappers::BuildingMapper::splitLevel("_5"));
}

TEST(Mappers_BuildingMapperTests, WildcardMatching)
{
	EXPECT_TRUE(mappers::BuildingMapping::wildcardMatch("*", ""));
	EXPECT_TRUE(mappers::BuildingMapping::wildcardMatch("*", "anything"));
	EXPECT_TRUE(mappers::BuildingMapping::wildcardMatch("*_mines", "gold_mines"));
	EXPECT_FALSE(mappers::BuildingMapping::wildcardMatch("*_mines", "gold_mines_extra"));
	EXPECT_TRUE(mappers::BuildingMapping::wildcardMatch("a*b*c", "aXbYbZc"));
	EXPECT_FALSE(mappers::BuildingMapping::wildcardMatch("a*b*c", "aXbYbZ"));
	EXPECT_TRUE(mappers::BuildingMapping::wildcardMatch("walls", "walls"));
	EXPECT_FALSE(mappers::BuildingMapping::wildcardMatch("walls", "wall"));
	EXPECT_FALSE(mappers::BuildingMapping::wildcardMatch("", "walls"));
}
