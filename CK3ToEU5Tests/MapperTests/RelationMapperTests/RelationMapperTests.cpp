#include "RelationMapper/RelationMapper.h"
#include "gtest/gtest.h"

TEST(Mappers_RelationMapperTests, anUnmappedRelationGoesNowhere)
{
	std::stringstream input;
	input << "link = { eu5 = rival ck3 = rival }";
	mappers::RelationMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_FALSE(mapper.getEU5Relation("crush"));
}

TEST(Mappers_RelationMapperTests, relationsAreMutualUnlessOneWay)
{
	std::stringstream input;
	input << "link = { eu5 = rival ck3 = rival ck3 = nemesis }\n";
	input << "link = { eu5 = opinion_angry ck3 = grudge one_way = yes }\n";
	mappers::RelationMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ((mappers::EU5Relation{"rival", false}), mapper.getEU5Relation("nemesis"));
	EXPECT_EQ((mappers::EU5Relation{"opinion_angry", true}), mapper.getEU5Relation("grudge"));
}

TEST(Mappers_RelationMapperTests, theFirstLinkOfARelationWinsAndALinkWithoutEU5IsSkipped)
{
	std::stringstream input;
	input << "link = { ck3 = friend }\n";
	input << "link = { eu5 = opinion_good_relations ck3 = friend }\n";
	input << "link = { eu5 = opinion_angry ck3 = friend }\n";
	mappers::RelationMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ((mappers::EU5Relation{"opinion_good_relations", false}), mapper.getEU5Relation("friend"));
}
