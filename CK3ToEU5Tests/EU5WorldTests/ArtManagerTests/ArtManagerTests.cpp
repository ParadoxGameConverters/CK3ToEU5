#include "ArtManager/ArtManager.h"
#include "ArtifactManager/ArtifactManager.h"
#include "CharacterManager/CK3Character.h"
#include "Color.h"
#include "CountryManager/EU5Country.h"
#include "TitleManager/Title.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
std::shared_ptr<EU5::Country> makeRealm(const std::string& tag, const long long rulerID, const std::string& capital)
{
	std::stringstream characterInput;
	std::stringstream titleInput("key=k_" + tag);
	auto title = std::make_shared<CK3::Title>(titleInput, rulerID, commonItems::Color::Factory());
	title->setHolder(std::make_shared<CK3::Character>(characterInput, rulerID));
	auto country = std::make_shared<EU5::Country>(tag);
	country->setSourceTitle(title);
	country->setLocations({capital});
	country->getDetails().capital = capital;
	return country;
}
} // namespace

TEST(EU5World_ArtManagerTests, theFinestArtifactsOfRulersBecomeWorksOfArtInTheirCapital)
{
	// Castile's king has an illustrious crown and a common sword; a courtier has a famed tapestry; the king's famed pelt has no
	// EU5 counterpart.
	std::stringstream input;
	input << "artifacts={ 1={ name=\"Crown of Leon\" description=\"Old and heavy.\" type=regalia rarity=illustrious owner=7 quality=120 ";
	input << "history={ entries={ { type=created date=1250.1.1 } } } } ";
	input << "2={ name=\"Plain Sword\" type=sword rarity=common owner=7 quality=20 } ";
	input << "3={ name=\"Tapestry\" type=tapestry rarity=famed owner=99 quality=60 } ";
	input << "4={ name=\"Bear Pelt\" type=animal_hide rarity=famed owner=7 quality=60 } }";
	CK3::ArtifactManager artifacts;
	artifacts.loadArtifacts(input);
	std::stringstream rules(
		 "rarity = famed rarity = illustrious link = { eu5 = regalia ck3 = regalia } link = { eu5 = weapon ck3 = sword } "
		 "link = { eu5 = painting ck3 = tapestry }");
	mappers::ArtMapper artMapper;
	artMapper.loadMappingRules(rules);
	const std::map<std::string, std::shared_ptr<EU5::Country>> countries{{"CAS", makeRealm("CAS", 7, "toledo")}};

	EU5::ArtManager artManager;
	artManager.importArtifacts(countries, artifacts, artMapper, date("1326.1.1"), date("1337.4.1"));

	EXPECT_THAT(artManager.getWorksOfArt(), testing::ElementsAre(EU5::WorkOfArt{"regalia", "ck3_artifact_1", "toledo", 100, date("1261.1.1")}));
	EXPECT_EQ("Crown of Leon", artManager.getLocalizations().at("ck3_artifact_1").at("english"));
	EXPECT_EQ("Old and heavy.", artManager.getLocalizations().at("ck3_artifact_1_desc").at("english"));
}

TEST(EU5World_ArtManagerTests, aSaveFromAfterTheStartKeepsTheAgeOfItsArt)
{
	// A crown made twenty years before a 1400 save is twenty years old when the game starts in 1337, too.
	std::stringstream input;
	input << "artifacts={ 1={ name=\"Crown of Leon\" type=regalia rarity=illustrious owner=7 quality=50 ";
	input << "history={ entries={ { type=created date=1380.1.1 } } } } }";
	CK3::ArtifactManager artifacts;
	artifacts.loadArtifacts(input);
	std::stringstream rules("rarity = illustrious link = { eu5 = regalia ck3 = regalia }");
	mappers::ArtMapper artMapper;
	artMapper.loadMappingRules(rules);
	const std::map<std::string, std::shared_ptr<EU5::Country>> countries{{"CAS", makeRealm("CAS", 7, "toledo")}};

	EU5::ArtManager artManager;
	artManager.importArtifacts(countries, artifacts, artMapper, date("1400.6.1"), date("1337.4.1"));

	EXPECT_THAT(artManager.getWorksOfArt(), testing::ElementsAre(EU5::WorkOfArt{"regalia", "ck3_artifact_1", "toledo", 50, date("1317.1.1")}));
}
