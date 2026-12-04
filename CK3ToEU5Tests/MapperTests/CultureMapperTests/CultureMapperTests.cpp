#include "CultureMapper/CultureMapper.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

using testing::UnorderedElementsAre;

TEST(Mappers_CultureMapperTests, NonMatchGivesEmptyOptional)
{
	std::stringstream input;
	input << "link = { eu5 = swedish ck3 = swedish }";
	mappers::CultureMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_FALSE(mapper.cultureMatch("danish", "", {}, ""));
	EXPECT_FALSE(mapper.isMappedCK3Culture("danish"));
}

TEST(Mappers_CultureMapperTests, SimpleCultureMatches)
{
	std::stringstream input;
	input << "link = { eu5 = swedish ck3 = swedish ck3 = old_swedish }";
	mappers::CultureMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("swedish", mapper.cultureMatch("swedish", "", {}, ""));
	EXPECT_EQ("swedish", mapper.cultureMatch("old_swedish", "catholic", {"stockholm"}, "SWE"));
	EXPECT_TRUE(mapper.isMappedCK3Culture("old_swedish"));
	EXPECT_THAT(mapper.getEU5Cultures(), UnorderedElementsAre("swedish"));
}

TEST(Mappers_CultureMapperTests, LinksWithoutEitherSideAreSkipped)
{
	std::stringstream input;
	input << "link = { ck3 = swedish }\n";
	input << "link = { eu5 = danish }\n";
	input << "link = { eu5 = norwegian ck3 = norwegian }";
	mappers::CultureMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ(1, mapper.getRules().size());
	EXPECT_FALSE(mapper.cultureMatch("swedish", "", {}, ""));
}

TEST(Mappers_CultureMapperTests, RegionalMatchNeedsTheRegion)
{
	std::stringstream input;
	input << "link = { eu5 = finnish ck3 = finnish region = finland_area }\n";
	input << "link = { eu5 = karelian ck3 = finnish }";
	mappers::CultureMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("finnish", mapper.cultureMatch("finnish", "", {"turku", "finland_area", "scandinavian_region"}, ""));
	EXPECT_EQ("karelian", mapper.cultureMatch("finnish", "", {"vyborg", "karelia_area"}, ""));
	EXPECT_EQ("karelian", mapper.cultureMatch("finnish", "", {}, ""));
}

TEST(Mappers_CultureMapperTests, ReligionAndOwnerQualifiersMustMatch)
{
	std::stringstream input;
	input << "link = { eu5 = mozarabic ck3 = andalusian religion = catholic }\n";
	input << "link = { eu5 = sicilian ck3 = andalusian owner = SIC }\n";
	input << "link = { eu5 = andalusian ck3 = andalusian }";
	mappers::CultureMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("mozarabic", mapper.cultureMatch("andalusian", "catholic", {}, "SIC"));
	EXPECT_EQ("sicilian", mapper.cultureMatch("andalusian", "sunni", {}, "SIC"));
	EXPECT_EQ("andalusian", mapper.cultureMatch("andalusian", "sunni", {}, "GRA"));
	EXPECT_EQ("andalusian", mapper.cultureMatch("andalusian", "", {}, ""));
}

TEST(Mappers_CultureMapperTests, RegionalMatchSkipsNonRegionalRules)
{
	std::stringstream input;
	input << "link = { eu5 = karelian ck3 = finnish }\n";
	input << "link = { eu5 = finnish ck3 = finnish region = finland_area }";
	mappers::CultureMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("finnish", mapper.cultureRegionalMatch("finnish", "", {"finland_area"}, ""));
	EXPECT_FALSE(mapper.cultureRegionalMatch("finnish", "", {"karelia_area"}, ""));
}

TEST(Mappers_CultureMapperTests, NonRegionalNonReligiousMatchSkipsQualifiedRules)
{
	std::stringstream input;
	input << "link = { eu5 = finnish ck3 = finnish region = finland_area }\n";
	input << "link = { eu5 = sami ck3 = finnish religion = sami_pagan }\n";
	input << "link = { eu5 = karelian ck3 = finnish }";
	mappers::CultureMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("karelian", mapper.cultureNonRegionalNonReligiousMatch("finnish", "sami_pagan", {"finland_area"}, ""));
}

TEST(Mappers_CultureMapperTests, OneToOneRussiansAreRuthenianButMuscovyStaysMuscovite)
{
	// The two rules culture_map.txt ships for russian.
	std::stringstream input;
	input << "link = { eu5 = muscovite ck3 = russian region = moscow_area region = suzdal_area region = vladimir_area region = tver_area "
				"region = yaroslavl_area region = nizhny_novgorod_area }\n";
	input << "link = { eu5 = ruthenian ck3 = russian }";
	mappers::CultureMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("muscovite", mapper.cultureMatch("russian", "", {"moscow", "moscow_area", "russian_region"}, ""));
	EXPECT_EQ("muscovite", mapper.cultureMatch("russian", "", {"tver", "tver_area", "russian_region"}, ""));
	EXPECT_EQ("ruthenian", mapper.cultureMatch("russian", "", {"kyiv", "right_bank_ukraine_area", "ruthenia_region"}, ""));
	EXPECT_EQ("ruthenian", mapper.cultureMatch("russian", "", {"novgorod", "west_novgorod_area", "russian_region"}, ""));
	EXPECT_EQ("ruthenian", mapper.cultureMatch("russian", "", {"lubeck", "holstein_area"}, "")); // Russians abroad too.
}
