#include "CountryRankMapper/CountryRankMapper.h"
#include "gtest/gtest.h"

TEST(Mappers_CountryRankMapperTests, UnknownTierGivesNothing)
{
	std::stringstream input;
	input << "link = { eu5 = rank_kingdom ck3 = kingdom }";
	mappers::CountryRankMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_FALSE(mapper.getEU5CountryRank("empire"));
	EXPECT_FALSE(mapper.getEU5CountryRank(""));
}

TEST(Mappers_CountryRankMapperTests, TiersCanBeMapped)
{
	std::stringstream input;
	input << "link = { eu5 = rank_empire ck3 = hegemony ck3 = empire }\n";
	input << "link = { eu5 = rank_county ck3 = county ck3 = barony }";
	mappers::CountryRankMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("rank_empire", mapper.getEU5CountryRank("hegemony"));
	EXPECT_EQ("rank_empire", mapper.getEU5CountryRank("empire"));
	EXPECT_EQ("rank_county", mapper.getEU5CountryRank("barony"));
}

TEST(Mappers_CountryRankMapperTests, FirstLinkWins)
{
	std::stringstream input;
	input << "link = { eu5 = rank_empire ck3 = empire }\n";
	input << "link = { eu5 = rank_kingdom ck3 = empire }";
	mappers::CountryRankMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("rank_empire", mapper.getEU5CountryRank("empire"));
}

TEST(Mappers_CountryRankMapperTests, TierCanBeReadOffATitle)
{
	EXPECT_EQ("hegemony", mappers::CountryRankMapper::getTierForTitle("h_china"));
	EXPECT_EQ("empire", mappers::CountryRankMapper::getTierForTitle("e_hre"));
	EXPECT_EQ("kingdom", mappers::CountryRankMapper::getTierForTitle("k_sweden"));
	EXPECT_EQ("duchy", mappers::CountryRankMapper::getTierForTitle("d_uppland"));
	EXPECT_EQ("county", mappers::CountryRankMapper::getTierForTitle("c_uppsala"));
	EXPECT_EQ("barony", mappers::CountryRankMapper::getTierForTitle("b_uppsala"));
	EXPECT_FALSE(mappers::CountryRankMapper::getTierForTitle("x_nonsense"));
	EXPECT_FALSE(mappers::CountryRankMapper::getTierForTitle("dynn_title_1"));
	EXPECT_FALSE(mappers::CountryRankMapper::getTierForTitle("k_"));
	EXPECT_FALSE(mappers::CountryRankMapper::getTierForTitle(""));
}
