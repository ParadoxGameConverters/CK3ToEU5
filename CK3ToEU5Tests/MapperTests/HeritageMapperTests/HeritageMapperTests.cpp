#include "HeritageMapper/HeritageMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
#include <gmock/gmock-more-matchers.h>

using testing::ElementsAre;
using testing::IsEmpty;

TEST(Mappers_HeritageMapperTests, UnknownHeritageGivesNothing)
{
	std::stringstream input;
	input << "link = { heritage = heritage_north_germanic eu5 = scandinavian_group }";
	mappers::HeritageMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_THAT(mapper.getEU5CultureGroups("heritage_west_slavic"), IsEmpty());
}

TEST(Mappers_HeritageMapperTests, HeritageGivesGroupsInFileOrderWithoutDuplicates)
{
	std::stringstream input;
	input << "link = { heritage = heritage_north_germanic eu5 = scandinavian_group eu5 = germanic_group eu5 = scandinavian_group }";
	mappers::HeritageMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_THAT(mapper.getEU5CultureGroups("heritage_north_germanic"), ElementsAre("scandinavian_group", "germanic_group"));
}

TEST(Mappers_HeritageMapperTests, FirstLinkWinsForDuplicateHeritages)
{
	std::stringstream input;
	input << "link = { heritage = heritage_north_germanic eu5 = scandinavian_group }\n";
	input << "link = { heritage = heritage_north_germanic eu5 = germanic_group }";
	mappers::HeritageMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_THAT(mapper.getEU5CultureGroups("heritage_north_germanic"), ElementsAre("scandinavian_group"));
}
