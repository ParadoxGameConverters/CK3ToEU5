#include "NicknameMapper/NicknameMapper.h"
#include "gtest/gtest.h"

TEST(Mappers_NicknameMapperTests, UnknownNicknameGivesNothing)
{
	std::stringstream input;
	input << "link = { eu5 = the_old ck3 = nick_the_old }";
	mappers::NicknameMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_FALSE(mapper.getEU5Nickname("nick_the_honest"));
}

TEST(Mappers_NicknameMapperTests, NicknamesCanBeMapped)
{
	std::stringstream input;
	input << "link = { eu5 = the_bald ck3 = nick_the_bald ck3 = nick_the_actually_bald }";
	mappers::NicknameMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("the_bald", mapper.getEU5Nickname("nick_the_bald"));
	EXPECT_EQ("the_bald", mapper.getEU5Nickname("nick_the_actually_bald"));
}

TEST(Mappers_NicknameMapperTests, FirstLinkWins)
{
	std::stringstream input;
	input << "link = { eu5 = the_old ck3 = nick_the_old }\n";
	input << "link = { eu5 = the_young ck3 = nick_the_old }";
	mappers::NicknameMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("the_old", mapper.getEU5Nickname("nick_the_old"));
}

TEST(Mappers_NicknameMapperTests, LinksWithoutEU5NicknameAreIgnored)
{
	std::stringstream input;
	input << "link = { ck3 = nick_the_old }";
	mappers::NicknameMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_FALSE(mapper.getEU5Nickname("nick_the_old"));
}
