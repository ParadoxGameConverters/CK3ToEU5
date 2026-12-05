#include "CountryTemplateMapper/CountryTemplateMapper.h"
#include "gtest/gtest.h"

namespace
{
mappers::CountryProfile profile(const std::string& government,
	 const std::string& religion,
	 const std::string& religionGroup,
	 const std::set<std::string>& geography,
	 const bool coastal)
{
	mappers::CountryProfile theProfile;
	theProfile.government = government;
	theProfile.religion = religion;
	theProfile.religionGroup = religionGroup;
	theProfile.geography = geography;
	theProfile.coastal = coastal;
	return theProfile;
}
} // namespace

TEST(Mappers_CountryTemplateMapperTests, aCountryNoLinkFitsGetsNoTemplate)
{
	std::stringstream input;
	input << "link = { template = catholic_monarchy religion = catholic }";
	mappers::CountryTemplateMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_FALSE(mapper.getTemplate(profile("monarchy", "sunni", "muslim", {"cairo", "egypt_region"}, true)));
}

TEST(Mappers_CountryTemplateMapperTests, theFirstFittingLinkWins)
{
	std::stringstream input;
	input << "link = { template = iberian_monarchy religion = catholic geography = iberia_region coastal = yes }\n";
	input << "link = { template = iberian_monarchy_no_coast religion = catholic geography = iberia_region }\n";
	input << "link = { template = catholic_monarchy religion = catholic }\n";
	mappers::CountryTemplateMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("iberian_monarchy", mapper.getTemplate(profile("monarchy", "catholic", "christian", {"lisboa", "iberia_region"}, true)));
	EXPECT_EQ("iberian_monarchy_no_coast", mapper.getTemplate(profile("monarchy", "catholic", "christian", {"madrid", "iberia_region"}, false)));
	EXPECT_EQ("catholic_monarchy", mapper.getTemplate(profile("monarchy", "catholic", "christian", {"paris", "france_region"}, true)));
}

TEST(Mappers_CountryTemplateMapperTests, anyOfARepeatedConditionIsEnough)
{
	std::stringstream input;
	input << "link = { template = subsaharan_tribe government = tribe geography = west_africa geography = east_africa }\n";
	mappers::CountryTemplateMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("subsaharan_tribe", mapper.getTemplate(profile("tribe", "bantu_religion", "folk_african_group", {"aksum", "east_africa"}, false)));
	EXPECT_FALSE(mapper.getTemplate(profile("monarchy", "bantu_religion", "folk_african_group", {"aksum", "east_africa"}, false)));
	EXPECT_FALSE(mapper.getTemplate(profile("tribe", "norse", "folk_european_group", {"uppsala", "western_europe"}, false)));
}

TEST(Mappers_CountryTemplateMapperTests, aReligionGroupCoversItsReligions)
{
	std::stringstream input;
	input << "link = { template = muslim_monarchy religion_group = muslim }\n";
	mappers::CountryTemplateMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("muslim_monarchy", mapper.getTemplate(profile("monarchy", "shia", "muslim", {"baghdad"}, true)));
}

TEST(Mappers_CountryTemplateMapperTests, aLinkWithoutATemplateIsSkipped)
{
	std::stringstream input;
	input << "link = { religion = catholic }\n";
	input << "link = { template = eastern_european_monarchy }\n";
	mappers::CountryTemplateMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("eastern_european_monarchy", mapper.getTemplate(profile("monarchy", "catholic", "christian", {"paris"}, true)));
}
