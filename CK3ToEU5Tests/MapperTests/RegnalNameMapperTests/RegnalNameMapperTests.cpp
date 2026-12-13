#include "RegnalNameMapper/RegnalNameMapper.h"
#include "gtest/gtest.h"

TEST(Mappers_RegnalNameMapperTests, UnknownRegnalNameGivesNothing)
{
	std::stringstream input;
	input << "link = { eu5 = name_adrian ck3 = Hadrianus_regnal }";
	mappers::RegnalNameMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_FALSE(mapper.getEU5RegnalName("Sixtus"));
}

TEST(Mappers_RegnalNameMapperTests, RegnalNamesCanBeMapped)
{
	std::stringstream input;
	input << "link = { eu5 = name_nicholas ck3 = Nicolaus ck3 = Nicolaus_regnal }";
	mappers::RegnalNameMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("name_nicholas", mapper.getEU5RegnalName("Nicolaus"));
	EXPECT_EQ("name_nicholas", mapper.getEU5RegnalName("Nicolaus_regnal"));
}

TEST(Mappers_RegnalNameMapperTests, FirstLinkWins)
{
	std::stringstream input;
	input << "link = { eu5 = name_john ck3 = Ioannes_regnal }\n";
	input << "link = { eu5 = name_johan ck3 = Ioannes_regnal }";
	mappers::RegnalNameMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("name_john", mapper.getEU5RegnalName("Ioannes_regnal"));
}

TEST(Mappers_RegnalNameMapperTests, LinksWithoutEU5NameAreIgnored)
{
	std::stringstream input;
	input << "link = { ck3 = Ioannes_regnal }";
	mappers::RegnalNameMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_FALSE(mapper.getEU5RegnalName("Ioannes_regnal"));
}
