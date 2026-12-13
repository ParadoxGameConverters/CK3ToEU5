#include "CK3LocalizationLoader/CK3LocalizationLoader.h"
#include "CK3TraitLoader/CK3TraitLoader.h"
#include "CharacterManager/CK3CharacterManager.h"
#include "CultureManager/CK3CultureManager.h"
#include "DynastyManager/CK3DynastyManager.h"
#include "ReligionManager/CK3ReligionManager.h"
#include "TitleManager/TitleManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
// Anonymised from an 1178 save. A ruler, his courtier, a councilor, a landed councilor, his spouse, and a dead man.
std::stringstream characterInput()
{
	std::stringstream input;
	input << "100={\n";
	input << "\tfirst_name=\"Shaozong_7ECD_5B97\"\n";
	input << "\tbirth=1135.1.1\n";
	input << "\tculture=47\n";
	input << "\trite=34\n";
	input << "\tdynasty_house=9597\n";
	input << "\tskill={ 9 8 2 8 10 3 }\n";
	input << "\ttraits={ 2 0 }\n";
	input << "\tfamily_data={ primary_spouse=101 spouse=101 child={ 102 103 } }\n";
	input << "\talive_data={\n";
	input << "\t\tpiety={ currency=600 accumulated=1200 }\n";
	input << "\t\tprestige={ currency=450 }\n";
	input << "\t\tgold={ value=12.5 }\n";
	input << "\t\tvariables={ data={ { flag=passed_provincial_exam data={ } } } }\n";
	input << "\t}\n";
	input << "\tlanded_data={\n";
	input << "\t\tdomain={ 10 11 }\n";
	input << "\t\tlaws={ male_only_law }\n";
	input << "\t\tvassal_power_value=453.99\n";
	input << "\t\tgovernment=feudal_government\n";
	input << "\t\trealm_capital=11\n";
	input << "\t\tcouncil={ 2717908995 12147 }\n";
	input << "\t}\n";
	input << "}\n";
	input << "101={ first_name=\"Anna\" birth=1140.1.1 female=yes culture=999 rite=999 dynasty_house=4294967295 }\n";
	input << "102={ first_name=\"William\" birth=1160.1.1 dynasty_house=9597 court_data={ employer=100 knight=yes } }\n";
	input << "103={ first_name=\"Robert\" birth=1161.1.1 court_data={ employer=100 council_task=11175 } }\n";
	input << "104={ first_name=\"Odo\" birth=1150.1.1 court_data={ council_task=5450 } landed_data={ domain={ 12 } government=feudal_government } }\n";
	input << "105={ first_name=\"Gone\" birth=1100.1.1 rite=0 dead_data={ date=1177.1.23 domain={ 10 } prune=no } }\n";
	input << "106=none\n";
	return input;
}
} // namespace

TEST(CK3World_CharacterTests, characterCanBeLoaded)
{
	auto input = characterInput();
	CK3::CharacterManager manager;
	manager.loadCharacters(input);

	EXPECT_EQ(6, manager.getCharacters().size());
	const auto& ruler = manager.getCharacter(100);
	ASSERT_TRUE(ruler);
	EXPECT_EQ("Shaozong_7ECD_5B97", ruler->getNameKey());
	EXPECT_EQ(date(1135, 1, 1), ruler->getBirthDate());
	EXPECT_FALSE(ruler->isFemale());
	EXPECT_FALSE(ruler->isDead());
	EXPECT_EQ(47, ruler->getCultureID());
	EXPECT_EQ(34, ruler->getRiteID());
	EXPECT_EQ(9597, ruler->getHouseID());
	EXPECT_EQ(9, ruler->getSkills().diplomacy);
	EXPECT_EQ(8, ruler->getSkills().martial);
	EXPECT_EQ(2, ruler->getSkills().stewardship);
	EXPECT_EQ(8, ruler->getSkills().intrigue);
	EXPECT_EQ(10, ruler->getSkills().learning);
	EXPECT_EQ(3, ruler->getSkills().prowess);
	EXPECT_THAT(ruler->getTraitIDs(), testing::ElementsAre(2, 0));
	EXPECT_EQ(101, ruler->getSpouseID());
	EXPECT_THAT(ruler->getChildrenIDs(), testing::ElementsAre(102, 103));
	EXPECT_DOUBLE_EQ(600, ruler->getPiety()); // current, not accumulated.
	EXPECT_DOUBLE_EQ(450, ruler->getPrestige());
	EXPECT_DOUBLE_EQ(12.5, ruler->getGold());
	ASSERT_TRUE(ruler->getDomain());
	EXPECT_THAT(ruler->getDomain()->getDomainIDs(), testing::ElementsAre(10, 11));
	EXPECT_EQ("feudal_government", ruler->getDomain()->getGovernment());
	EXPECT_EQ(11, ruler->getDomain()->getRealmCapitalID());
	EXPECT_DOUBLE_EQ(453.99, ruler->getDomain()->getVassalPowerValue());
	EXPECT_TRUE(ruler->getDomain()->getLaws().contains("male_only_law"));
	EXPECT_FALSE(manager.getCharacter(106));
}

TEST(CK3World_CharacterTests, courtiersCouncilorsAndTheDeadAreRecognized)
{
	auto input = characterInput();
	CK3::CharacterManager manager;
	manager.loadCharacters(input);

	EXPECT_TRUE(manager.getCharacter(101)->isFemale());
	EXPECT_FALSE(manager.getCharacter(101)->getHouseID()); // 4294967295 is lowborn.
	EXPECT_TRUE(manager.getCharacter(102)->isKnight());
	EXPECT_FALSE(manager.getCharacter(102)->isCouncilor());
	EXPECT_EQ(100, manager.getCharacter(102)->getEmployerID());
	EXPECT_TRUE(manager.getCharacter(103)->isCouncilor());

	const auto& dead = manager.getCharacter(105);
	EXPECT_TRUE(dead->isDead());
	EXPECT_EQ(date(1177, 1, 23), dead->getDeathDate());
	EXPECT_EQ(0, dead->getRiteID());
	EXPECT_FALSE(dead->getDomain()); // the dead keep their domain inside dead_data; it's not theirs anymore.
}

TEST(CK3World_CharacterTests, charactersLinkToEachOther)
{
	auto input = characterInput();
	CK3::CharacterManager manager;
	manager.loadCharacters(input);
	std::stringstream more;
	more << "107={ first_name=\"Lonely\" family_data={ primary_spouse=999 } court_data={ employer=998 } }\n";
	manager.loadCharacters(more);
	manager.linkCharacters();

	ASSERT_TRUE(manager.getCharacter(100)->getSpouse());
	EXPECT_EQ("Anna", manager.getCharacter(100)->getSpouse()->getNameKey());
	ASSERT_TRUE(manager.getCharacter(102)->getEmployer());
	EXPECT_EQ(100, manager.getCharacter(102)->getEmployer()->getID());
	// Pruned spouses and employers are forgotten quietly.
	EXPECT_FALSE(manager.getCharacter(107)->getSpouse());
	EXPECT_FALSE(manager.getCharacter(107)->getSpouseID());
	EXPECT_FALSE(manager.getCharacter(107)->getEmployerID());
}

TEST(CK3World_CharacterTests, culturesAndRitesAreLinkedAndSideloadedFromHouseHeads)
{
	auto input = characterInput();
	CK3::CharacterManager manager;
	manager.loadCharacters(input);

	std::stringstream cultureInput;
	cultureInput << "cultures={ 47={ culture_template=\"han\" name=\"han\" } }\n";
	CK3::CultureManager cultureManager;
	cultureManager.loadCultures(cultureInput, commonItems::Color::Factory());
	std::stringstream riteInput;
	riteInput << "database={ 34={ rite_type=chan_rite } 0={ rite_type=roman_rite } }\n";
	CK3::ReligionManager religionManager;
	religionManager.loadRites(riteInput, commonItems::Color::Factory());
	std::stringstream dynastyInput;
	dynastyInput << "dynasty_house={ 9597={ name=\"dynn_Zhao\" head_of_house=100 dynasty=1 } }\n";
	CK3::DynastyManager dynastyManager;
	dynastyManager.loadDynasties(dynastyInput);

	manager.linkCultures(cultureManager);
	manager.linkRites(religionManager);
	dynastyManager.linkHeads(manager);
	manager.linkHouses(dynastyManager);

	EXPECT_EQ("han", manager.getCharacter(100)->getCulture()->getName());
	EXPECT_EQ("chan_rite", manager.getCharacter(100)->getRite()->getName());
	EXPECT_EQ("roman_rite", manager.getCharacter(105)->getRite()->getName());
	// Anna's culture and rite don't exist; she's dropped them and has no house to borrow from.
	EXPECT_FALSE(manager.getCharacter(101)->getCulture());
	EXPECT_FALSE(manager.getCharacter(101)->getCultureID());
	// William has no culture of his own, so he gets his house head's.
	ASSERT_TRUE(manager.getCharacter(102)->getHouse());
	ASSERT_TRUE(manager.getCharacter(102)->getCulture());
	EXPECT_EQ("han", manager.getCharacter(102)->getCulture()->getName());
	EXPECT_EQ("chan_rite", manager.getCharacter(102)->getRite()->getName());
}

TEST(CK3World_CharacterTests, missingHousesAreWarnedAndDropped)
{
	std::stringstream input;
	input << "1={ first_name=\"Bob\" dynasty_house=55 }\n";
	CK3::CharacterManager manager;
	manager.loadCharacters(input);
	const CK3::DynastyManager dynastyManager;

	EXPECT_NO_THROW(manager.linkHouses(dynastyManager));
	EXPECT_FALSE(manager.getCharacter(1)->getHouse());
	EXPECT_FALSE(manager.getCharacter(1)->getHouseID());
}

TEST(CK3World_CharacterTests, domainsAreLinkedAndMissingTitlesDropped)
{
	auto input = characterInput();
	CK3::CharacterManager manager;
	manager.loadCharacters(input);
	std::stringstream titleInput;
	titleInput << "landed_titles={ 10={ key=d_test holder=100 } 11={ key=c_test holder=100 } }\n";
	CK3::TitleManager titleManager;
	titleManager.loadTitles(titleInput, commonItems::Color::Factory());
	manager.linkTitles(titleManager);

	const auto& domain = manager.getCharacter(100)->getDomain();
	ASSERT_EQ(2, domain->getDomain().size());
	EXPECT_EQ("d_test", domain->getDomain()[0]->getName());
	EXPECT_EQ("d_test", manager.getCharacter(100)->getPrimaryTitle()->getName());
	EXPECT_EQ("c_test", domain->getRealmCapital()->getName());
	EXPECT_EQ("feudal_government", manager.getCharacter(100)->getGovernment());
	EXPECT_TRUE(manager.getCharacter(104)->getDomain()->getDomain().empty()); // title 12 doesn't exist.

	manager.getCharacter(100)->dropTitleFromDomain(10);
	ASSERT_EQ(1, domain->getDomain().size());
	EXPECT_EQ("c_test", domain->getDomain()[0]->getName());
}

TEST(CK3World_CharacterTests, traitsComeFromTheSaveLookupFirst)
{
	auto input = characterInput();
	CK3::CharacterManager manager;
	manager.loadCharacters(input);
	std::stringstream traitInput;
	traitInput << "brave = { }\ncraven = { }\nshy = { }\n";
	CK3::TraitLoader traitLoader;
	traitLoader.loadTraits(traitInput);

	// Save lookup: 0-based. CK3ToEU4 was off by one here.
	manager.linkTraits({"education_intrigue_1", "lustful", "ambitious"}, traitLoader);
	EXPECT_THAT(manager.getCharacter(100)->getTraits(), testing::UnorderedElementsAre("ambitious", "education_intrigue_1"));
	EXPECT_TRUE(manager.getCharacter(100)->hasTrait("ambitious"));

	// No lookup in the save: count from the CK3 files.
	manager.linkTraits({}, traitLoader);
	EXPECT_THAT(manager.getCharacter(100)->getTraits(), testing::UnorderedElementsAre("shy", "brave"));
}

TEST(CK3World_CharacterTests, namesAreLocalized)
{
	auto input = characterInput();
	CK3::CharacterManager manager;
	manager.loadCharacters(input);
	std::stringstream locInput;
	locInput << "l_english:\n Shaozong_7ECD_5B97:0 \"Shaozong\"\n";
	CK3::LocalizationLoader localizationLoader;
	localizationLoader.loadLocalizations(locInput);
	manager.localizeNames(localizationLoader);

	EXPECT_EQ("Shaozong", manager.getCharacter(100)->getName());
	EXPECT_EQ("Anna", manager.getCharacter(101)->getName()); // no localization, the key stays.
}

TEST(CK3World_CharacterTests, regnalNamesAreLocalizedInEveryLanguage)
{
	// Mats became pope as Hadrian; Bob took a name nobody wrote down.
	std::stringstream input;
	input << "1={ first_name=\"Mats\" regnal_name=\"Hadrianus_regnal\" }\n";
	input << "2={ first_name=\"Bob\" regnal_name=\"Nobody_regnal\" }\n";
	input << "3={ first_name=\"Anna\" }\n";
	CK3::CharacterManager manager;
	manager.loadCharacters(input);
	std::stringstream englishLoc;
	englishLoc << "l_english:\n Hadrianus_regnal:0 \"Hadrianus\"\n";
	std::stringstream frenchLoc;
	frenchLoc << "l_french:\n Hadrianus_regnal:0 \"Adrien\"\n";
	CK3::LocalizationLoader localizationLoader;
	localizationLoader.loadLocalizations(englishLoc);
	localizationLoader.loadLocalizations(frenchLoc);
	manager.localizeRegnalNames(localizationLoader);

	EXPECT_EQ("Hadrianus_regnal", manager.getCharacter(1)->getRegnalNameKey());
	EXPECT_THAT(manager.getCharacter(1)->getRegnalNames(),
		 testing::UnorderedElementsAre(testing::Pair("english", "Hadrianus"), testing::Pair("french", "Adrien")));
	EXPECT_EQ("Nobody_regnal", manager.getCharacter(2)->getRegnalNameKey());
	EXPECT_TRUE(manager.getCharacter(2)->getRegnalNames().empty());
	EXPECT_TRUE(manager.getCharacter(3)->getRegnalNameKey().empty());
}

TEST(CK3World_CharacterTests, nicknamesAreLoadedWithTheSavesText)
{
	std::stringstream input;
	input << "1={ first_name=\"Vigraha\" nickname=nick_the_beautiful nickname_text=\"the Beautiful\" }\n";
	input << "2={ first_name=\"Anna\" }\n";
	CK3::CharacterManager manager;
	manager.loadCharacters(input);

	EXPECT_EQ("nick_the_beautiful", manager.getCharacter(1)->getNicknameKey());
	EXPECT_EQ("the Beautiful", manager.getCharacter(1)->getNicknameText());
	EXPECT_TRUE(manager.getCharacter(2)->getNicknameKey().empty());
}

TEST(CK3World_CharacterTests, nicknamesAreLocalizedInEveryLanguageUnlessBuiltOnTheFly)
{
	// "the Lord of Banamba" is built by the game from the realm. Its localization is no use to us; the save's text is.
	std::stringstream input;
	input << "1={ first_name=\"Bob\" nickname=nick_the_honest }\n";
	input << "2={ first_name=\"Kanafa\" nickname=nick_the_lord_of_realm nickname_text=\"the Lord of Banamba\" }\n";
	CK3::CharacterManager manager;
	manager.loadCharacters(input);
	std::stringstream englishLoc;
	englishLoc << "l_english:\n nick_the_honest:0 \"the Honest\"\n";
	englishLoc << " nick_the_lord_of_realm:0 \"the Lord of [CHARACTER.GetPrimaryTitle.GetBaseNameNoTooltip]\"\n";
	std::stringstream frenchLoc;
	frenchLoc << "l_french:\n nick_the_honest:0 \"le Franc\"\n";
	CK3::LocalizationLoader localizationLoader;
	localizationLoader.loadLocalizations(englishLoc);
	localizationLoader.loadLocalizations(frenchLoc);
	manager.localizeNames(localizationLoader);

	EXPECT_THAT(manager.getCharacter(1)->getNicknames(),
		 testing::UnorderedElementsAre(testing::Pair("english", "the Honest"), testing::Pair("french", "le Franc")));
	EXPECT_TRUE(manager.getCharacter(2)->getNicknames().empty());
	EXPECT_EQ("the Lord of Banamba", manager.getCharacter(2)->getNicknameText());
}
