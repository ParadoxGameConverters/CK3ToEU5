#include "LanguageMapper/LanguageMapper.h"
#include "gtest/gtest.h"

TEST(Mappers_LanguageMapperTests, UnknownLanguageGivesNothing)
{
	std::stringstream input;
	input << "link = { eu5 = norse_language ck3 = language_norse }";
	mappers::LanguageMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_FALSE(mapper.getEU5Language("language_finnic"));
}

TEST(Mappers_LanguageMapperTests, LanguagesCanBeMapped)
{
	std::stringstream input;
	input << "link = { eu5 = norse_language ck3 = language_norse ck3 = language_icelandic }";
	mappers::LanguageMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("norse_language", mapper.getEU5Language("language_norse"));
	EXPECT_EQ("norse_language", mapper.getEU5Language("language_icelandic"));
}

TEST(Mappers_LanguageMapperTests, FirstLinkWins)
{
	std::stringstream input;
	input << "link = { eu5 = norse_language ck3 = language_norse }\n";
	input << "link = { eu5 = german_language ck3 = language_norse }";
	mappers::LanguageMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("norse_language", mapper.getEU5Language("language_norse"));
}
