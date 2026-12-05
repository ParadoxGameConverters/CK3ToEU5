#include "CharacterManager/CK3Character.h"
#include "Color.h"
#include "CountryManager/CountryManager.h"
#include "DynastyManager/CK3Dynasty.h"
#include "DynastyManager/CK3House.h"
#include "LandedTitlesLoader/LandedTitle.h"
#include "TitleManager/Title.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(EU5World_CountryManagerTests, capitalStaysWhereTheRealmWantedIt)
{
	EXPECT_EQ("paris", EU5::CountryManager::pickCapital("paris", {"orleans", "paris"}));
}

TEST(EU5World_CountryManagerTests, aLostCapitalMovesToWhatTheRealmOwns)
{
	EXPECT_EQ("orleans", EU5::CountryManager::pickCapital("paris", {"orleans", "tours"}));
	EXPECT_EQ("orleans", EU5::CountryManager::pickCapital("", {"orleans", "tours"}));
}

TEST(EU5World_CountryManagerTests, noLandNoCapital)
{
	EXPECT_TRUE(EU5::CountryManager::pickCapital("paris", {}).empty());
}

TEST(EU5World_CountryManagerTests, genderLawDecidesTheHeirSelection)
{
	std::stringstream input;
	input << "link = { eu5 = salic_law ck3 = single_heir_succession_law gender = male_only_law }\n";
	input << "link = { eu5 = cognatic_primogeniture ck3 = single_heir_succession_law }\n";
	input << "link = { eu5 = partition_inheritance ck3 = partition_succession_law }\n";
	mappers::SuccessionMapper mapper;
	mapper.loadMappingRules(input);

	EXPECT_EQ("salic_law", EU5::CountryManager::pickHeirSelection({"male_only_law", "single_heir_succession_law", "crown_authority_2"}, mapper));
	EXPECT_EQ("cognatic_primogeniture", EU5::CountryManager::pickHeirSelection({"equal_law", "single_heir_succession_law"}, mapper));
	EXPECT_EQ("partition_inheritance", EU5::CountryManager::pickHeirSelection({"male_preference_law", "partition_succession_law"}, mapper));
	EXPECT_FALSE(EU5::CountryManager::pickHeirSelection({"crown_authority_2"}, mapper));
}

namespace
{
std::shared_ptr<CK3::Title> makeDynasticTitle(const std::string& name, const bool goodForRealmName, const bool titleAllows = true)
{
	std::stringstream dynastyInput(goodForRealmName ? "good_for_realm_name=yes" : "");
	auto house = std::make_shared<CK3::House>();
	house->setDynasty(std::make_shared<CK3::Dynasty>(dynastyInput, 1));
	house->setLocalizedNames({{"english", "Ottoman"}, {"german", "Osmanen"}});
	std::stringstream characterInput;
	auto holder = std::make_shared<CK3::Character>(characterInput, 1);
	holder->setHouse(house);

	std::stringstream titleInput("key=" + name);
	auto title = std::make_shared<CK3::Title>(titleInput, 1, commonItems::Color::Factory());
	std::stringstream landedInput(titleAllows ? "" : "can_be_named_after_dynasty=no");
	title->setLandedTitle(std::make_shared<CK3::LandedTitle>(landedInput, name, commonItems::Color::Factory()));
	title->setHolder(holder);
	return title;
}
} // namespace

TEST(EU5World_CountryManagerTests, monarchiesOfRealmNamingDynastiesGoByTheirDynasty)
{
	const auto& names = EU5::CountryManager::getDynasticNames(*makeDynasticTitle("e_anatolia", true), "monarchy", {});

	ASSERT_TRUE(names);
	EXPECT_THAT(names->first, testing::UnorderedElementsAre(testing::Pair("english", "Ottomans"), testing::Pair("german", "Osmanen")));
	EXPECT_THAT(names->second, testing::UnorderedElementsAre(testing::Pair("english", "Ottoman"), testing::Pair("german", "Osmanen")));
}

TEST(EU5World_CountryManagerTests, dynasticNamesNeedAMonarchyAKingdomAWillingTitleAndAWillingDynasty)
{
	EXPECT_FALSE(EU5::CountryManager::getDynasticNames(*makeDynasticTitle("e_anatolia", true), "republic", {}));
	EXPECT_FALSE(EU5::CountryManager::getDynasticNames(*makeDynasticTitle("d_sogut", true), "monarchy", {}));
	EXPECT_FALSE(EU5::CountryManager::getDynasticNames(*makeDynasticTitle("e_anatolia", false), "monarchy", {}));
	EXPECT_FALSE(EU5::CountryManager::getDynasticNames(*makeDynasticTitle("e_anatolia", true, false), "monarchy", {}));
	EXPECT_FALSE(EU5::CountryManager::getDynasticNames(*makeDynasticTitle("e_byzantium", true), "monarchy", {}));
}

TEST(EU5World_CountryManagerTests, aCadetBranchRulesUnderItsDynastysFirstName)
{
	const auto& title = makeDynasticTitle("k_ghazna", true);
	auto founders = std::make_shared<CK3::House>();
	founders->setDynasty(title->getHolder()->getHouse()->getDynasty());
	founders->setLocalizedNames({{"english", "Ghaznavid"}});
	title->getHolder()->getHouse()->setLocalizedNames({{"english", "Vemulavada Ghaznavid"}});
	const std::map<long long, std::shared_ptr<CK3::House>> houses{{5, founders}, {9, title->getHolder()->getHouse()}};

	const auto& names = EU5::CountryManager::getDynasticNames(*title, "monarchy", houses);

	ASSERT_TRUE(names);
	EXPECT_EQ("Ghaznavids", names->first.at("english"));
	EXPECT_EQ("Ghaznavid", names->second.at("english"));
}

TEST(EU5World_CountryManagerTests, hegemoniesAndMarkupNamesKeepTheTitlesName)
{
	EXPECT_FALSE(EU5::CountryManager::getDynasticNames(*makeDynasticTitle("h_china", true), "monarchy", {}));

	const auto& title = makeDynasticTitle("e_japan", true);
	title->getHolder()->getHouse()->setLocalizedNames({{"english", "ONCLICK:DYNASTY_HOUSE,25556 L; Ononomiya-ryu!!!"}});
	EXPECT_FALSE(EU5::CountryManager::getDynasticNames(*title, "monarchy", {}));
}
