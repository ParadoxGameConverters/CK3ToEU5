#include "ProvinceMapper/ProvinceMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
#include <gmock/gmock-more-matchers.h>

using testing::ElementsAre;
using testing::IsEmpty;

TEST(Mappers_ProvinceMapperTests, EmptyMappingsDefaultToEmpty)
{
	std::stringstream input;
	input << "0.0.0 = {\n";
	input << "}";
	mappers::ProvinceMapper mapper;
	mapper.loadProvinceMappings(input);

	EXPECT_TRUE(mapper.getEU5Locations(1).empty());
	EXPECT_TRUE(mapper.getCK3Provinces("stockholm").empty());
}

TEST(Mappers_ProvinceMapperTests, CanLookupEU5Locations)
{
	std::stringstream input;
	input << "0.0.0 = {\n";
	input << "	link = { ck3 = 2 ck3 = 1 eu5 = stockholm eu5 = uppsala }\n";
	input << "}";
	mappers::ProvinceMapper mapper;
	mapper.loadProvinceMappings(input);

	EXPECT_THAT(mapper.getEU5Locations(1), ElementsAre("stockholm", "uppsala"));
	EXPECT_THAT(mapper.getEU5Locations(2), ElementsAre("stockholm", "uppsala"));
	EXPECT_THAT(mapper.getEU5Locations(3), IsEmpty());
}

TEST(Mappers_ProvinceMapperTests, CanLookupCK3Provinces)
{
	std::stringstream input;
	input << "0.0.0 = {\n";
	input << "	link = { ck3 = 2 ck3 = 1 eu5 = stockholm eu5 = uppsala }\n";
	input << "}";
	mappers::ProvinceMapper mapper;
	mapper.loadProvinceMappings(input);

	EXPECT_THAT(mapper.getCK3Provinces("stockholm"), ElementsAre(2, 1));
	EXPECT_THAT(mapper.getCK3Provinces("uppsala"), ElementsAre(2, 1));
	EXPECT_THAT(mapper.getCK3Provinces("visby"), IsEmpty());
}

TEST(Mappers_ProvinceMapperTests, EmptyLinksAndBadIDsAreSkipped)
{
	std::stringstream input;
	input << "0.0.0 = {\n";
	input << "	link = { comment = \"wasteland\" }\n";
	input << "	link = { ck3 = 5 }\n";
	input << "	link = { eu5 = melnikovo }\n";
	input << "	link = { ck3 = 0 ck3 = -3 ck3 = 4 eu5 = stockholm }\n";
	input << "}";
	mappers::ProvinceMapper mapper;
	mapper.loadProvinceMappings(input);

	EXPECT_EQ(3, mapper.getMappings().size()); // Only the fully empty link is dropped on parsing, the half-empty ones are never used.
	EXPECT_THAT(mapper.getEU5Locations(5), IsEmpty());
	EXPECT_THAT(mapper.getCK3Provinces("melnikovo"), IsEmpty());
	EXPECT_THAT(mapper.getCK3Provinces("stockholm"), ElementsAre(4));
}

TEST(Mappers_ProvinceMapperTests, FirstLinkWinsForDuplicates)
{
	std::stringstream input;
	input << "0.0.0 = {\n";
	input << "	link = { ck3 = 1 eu5 = stockholm }\n";
	input << "	link = { ck3 = 1 eu5 = uppsala }\n";
	input << "	link = { ck3 = 2 eu5 = stockholm }\n";
	input << "}";
	mappers::ProvinceMapper mapper;
	mapper.loadProvinceMappings(input);

	EXPECT_THAT(mapper.getEU5Locations(1), ElementsAre("stockholm"));
	EXPECT_THAT(mapper.getEU5Locations(2), ElementsAre("stockholm"));
	EXPECT_THAT(mapper.getCK3Provinces("stockholm"), ElementsAre(1));
}

TEST(Mappers_ProvinceMapperTests, OnlyTheFirstVersionIsUsed)
{
	std::stringstream input;
	input << "0.0.0 = {\n";
	input << "	link = { ck3 = 1 eu5 = stockholm }\n";
	input << "}\n";
	input << "0.0.1 = {\n";
	input << "	link = { ck3 = 1 eu5 = uppsala }\n";
	input << "}";
	mappers::ProvinceMapper mapper;
	mapper.loadProvinceMappings(input);

	EXPECT_THAT(mapper.getEU5Locations(1), ElementsAre("stockholm"));
	EXPECT_THAT(mapper.getCK3Provinces("uppsala"), IsEmpty());
}

TEST(Mappers_ProvinceMapperTests, MappingsCanBeLoadedFromFile)
{
	mappers::ProvinceMapper mapper;
	mapper.loadProvinceMappings("TestFiles/configurables/province_mappings.txt");

	EXPECT_THAT(mapper.getEU5Locations(1), ElementsAre("stockholm"));
	EXPECT_THAT(mapper.getEU5Locations(3), ElementsAre("uppsala", "enkoping"));
}

TEST(Mappers_ProvinceMapperTests, VanillaFileIsPickedWithoutMods)
{
	const auto file = mappers::ProvinceMapper::getMappingsFileForMods("TestFiles/configurables", {});

	EXPECT_EQ(std::filesystem::path("TestFiles/configurables") / "province_mappings.txt", file);
}

TEST(Mappers_ProvinceMapperTests, VanillaFileIsPickedForModsWithoutMappings)
{
	const Mods mods{Mod("Some Other Mod", "mod/other/"), Mod("", "mod/nameless/")};
	const auto file = mappers::ProvinceMapper::getMappingsFileForMods("TestFiles/configurables", mods);

	EXPECT_EQ(std::filesystem::path("TestFiles/configurables") / "province_mappings.txt", file);
}

TEST(Mappers_ProvinceMapperTests, ModFileIsPickedForMapMods)
{
	const Mods mods{Mod("Some Other Mod", "mod/other/"), Mod("TestMod", "mod/testmod/")};
	const auto file = mappers::ProvinceMapper::getMappingsFileForMods("TestFiles/configurables", mods);

	EXPECT_EQ(std::filesystem::path("TestFiles/configurables") / "TestMod_province_mappings.txt", file);

	mappers::ProvinceMapper mapper;
	mapper.loadProvinceMappings(file);
	EXPECT_THAT(mapper.getEU5Locations(1), IsEmpty());
	EXPECT_THAT(mapper.getEU5Locations(7), ElementsAre("stockholm"));
}
