#include "DynastyMapper/DynastyMapper.h"
#include "gtest/gtest.h"

TEST(Mappers_DynastyMapperTests, unknownHousesGiveNothing)
{
	std::stringstream input("link = { eu5 = habsburg_dynasty ck3 = house_habsburg }");
	mappers::DynastyMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_FALSE(mapper.getEU5Dynasty("house_zahringen", "4711"));
	EXPECT_FALSE(mapper.getEU5Dynasty("", ""));
}

TEST(Mappers_DynastyMapperTests, housesAreFoundByTheirKeyOrTheirDynastysKey)
{
	std::stringstream input("link = { eu5 = habsburg_dynasty ck3 = house_habsburg }\nlink = { eu5 = piast_dynasty ck3 = 699 ck3 = 1029100 }");
	mappers::DynastyMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("habsburg_dynasty", mapper.getEU5Dynasty("house_habsburg", ""));
	EXPECT_EQ("piast_dynasty", mapper.getEU5Dynasty("", "699"));
	EXPECT_EQ("piast_dynasty", mapper.getEU5Dynasty("", "1029100"));
}

TEST(Mappers_DynastyMapperTests, theHouseKeyComesFirst)
{
	std::stringstream input("link = { eu5 = valois_dynasty ck3 = house_valois }\nlink = { eu5 = capet_dynasty ck3 = 25061 }");
	mappers::DynastyMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("valois_dynasty", mapper.getEU5Dynasty("house_valois", "25061"));
	EXPECT_EQ("capet_dynasty", mapper.getEU5Dynasty("house_bourbon", "25061"));
}

TEST(Mappers_DynastyMapperTests, firstLinkWinsAndLinksWithoutEU5DynastyAreIgnored)
{
	std::stringstream input("link = { ck3 = house_welf }\nlink = { eu5 = welfen_dynasty ck3 = house_welf }\nlink = { eu5 = este_dynasty ck3 = house_welf }");
	mappers::DynastyMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("welfen_dynasty", mapper.getEU5Dynasty("house_welf", ""));
}

TEST(Mappers_DynastyMapperTests, linksToDynastiesEU5DoesNotHaveAreDropped)
{
	std::stringstream input("link = { eu5 = habsburg_dynasty ck3 = house_habsburg }\nlink = { eu5 = made_up_dynasty ck3 = house_made_up }");
	mappers::DynastyMapper mapper;
	mapper.loadMappingRules(input);

	mapper.dropUnknownDynasties({"habsburg_dynasty", "piast_dynasty"});

	EXPECT_EQ("habsburg_dynasty", mapper.getEU5Dynasty("house_habsburg", ""));
	EXPECT_FALSE(mapper.getEU5Dynasty("house_made_up", ""));
}
