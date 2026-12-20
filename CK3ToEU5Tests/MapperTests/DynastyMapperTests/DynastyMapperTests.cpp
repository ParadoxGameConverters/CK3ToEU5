#include "DynastyMapper/DynastyMapper.h"
#include "gtest/gtest.h"

TEST(Mappers_DynastyMapperTests, unknownHousesGiveNothing)
{
	std::stringstream input("link = { eu5 = habsburg_dynasty ck3 = house_habsburg }");
	mappers::DynastyMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_FALSE(mapper.getEU5Dynasty("house_zahringen", "dynn_Zahringen"));
	EXPECT_FALSE(mapper.getEU5Dynasty("", ""));
}

TEST(Mappers_DynastyMapperTests, housesAreFoundByTheirKeyOrTheirDynastysName)
{
	std::stringstream input("link = { eu5 = habsburg_dynasty ck3 = house_habsburg }\nlink = { eu5 = piast_dynasty ck3 = dynn_Piast ck3 = dynn_PiastOther }");
	mappers::DynastyMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("habsburg_dynasty", mapper.getEU5Dynasty("house_habsburg", ""));
	EXPECT_EQ("piast_dynasty", mapper.getEU5Dynasty("", "dynn_Piast"));
	EXPECT_EQ("piast_dynasty", mapper.getEU5Dynasty("", "dynn_PiastOther"));
}

TEST(Mappers_DynastyMapperTests, theHouseKeyComesFirst)
{
	std::stringstream input("link = { eu5 = valois_dynasty ck3 = house_valois }\nlink = { eu5 = capet_dynasty ck3 = dynn_Capet }");
	mappers::DynastyMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("valois_dynasty", mapper.getEU5Dynasty("house_valois", "dynn_Capet"));
	EXPECT_EQ("capet_dynasty", mapper.getEU5Dynasty("house_bourbon", "dynn_Capet"));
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
