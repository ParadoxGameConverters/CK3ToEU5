#include "ArtMapper/ArtMapper.h"
#include "gtest/gtest.h"

TEST(Mappers_ArtMapperTests, onlyTheNamedRaritiesAreFineEnough)
{
	std::stringstream input;
	input << "rarity = famed\nrarity = illustrious\n";
	mappers::ArtMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_TRUE(mapper.isFineEnough("illustrious"));
	EXPECT_FALSE(mapper.isFineEnough("common"));
}

TEST(Mappers_ArtMapperTests, artifactTypesBecomeWorkOfArtTypes)
{
	std::stringstream input;
	input << "link = { eu5 = weapon ck3 = sword ck3 = dagger }\n";
	input << "link = { ck3 = book }\n";						// no eu5: skipped
	input << "link = { eu5 = regalia ck3 = sword }\n"; // sword is a weapon already
	mappers::ArtMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("weapon", mapper.getEU5Type("dagger"));
	EXPECT_EQ("weapon", mapper.getEU5Type("sword"));
	EXPECT_FALSE(mapper.getEU5Type("book"));
	EXPECT_FALSE(mapper.getEU5Type("animal_hide"));
}
