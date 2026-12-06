#include "CharacterManager/CK3Character.h"
#include "CharacterManager/CK3CharacterManager.h"
#include "CharacterManager/CharacterManager.h"
#include "Color.h"
#include "CountryManager/EU5Country.h"
#include "TitleManager/Title.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(EU5World_CharacterManagerTests, skillsBecomeAbilities)
{
	EXPECT_EQ(40, EU5::CharacterManager::toAbility(8, 4));
	EXPECT_EQ(100, EU5::CharacterManager::toAbility(20, 10));
	EXPECT_EQ(100, EU5::CharacterManager::toAbility(40, 30)); // the great are no greater than 100
	EXPECT_EQ(0, EU5::CharacterManager::toAbility(-3, 0));	 // the drunk no worse than 0
}

TEST(EU5World_CharacterManagerTests, birthdaysMoveWithTheStart)
{
	EXPECT_EQ(date("1408.3.4"), EU5::CharacterManager::shiftDate(date("1290.3.4"), 118));
	EXPECT_EQ(date("1290.3.4"), EU5::CharacterManager::shiftDate(date("1290.3.4"), 0));
	EXPECT_EQ(date("1293.2.28"), EU5::CharacterManager::shiftDate(date("1292.2.29"), 1));
	EXPECT_EQ(date("1307.3.4"), EU5::CharacterManager::shiftDate(date("1370.3.4"), -63)); // and back, for saves from after it
}

TEST(EU5World_CharacterManagerTests, keysAreLowercaseAndPlain)
{
	EXPECT_EQ("birger", EU5::CharacterManager::sanitizeKey("Birger"));
	EXPECT_EQ("jean_baptiste", EU5::CharacterManager::sanitizeKey("Jean-Baptiste"));
	EXPECT_EQ("lfgifu", EU5::CharacterManager::sanitizeKey("\xC3\x86lfgifu"));
	EXPECT_EQ("", EU5::CharacterManager::sanitizeKey("\xC3\x86"));
}

namespace
{
std::shared_ptr<EU5::Country> makeRealm(const std::string& tag, const std::shared_ptr<CK3::Character>& ruler)
{
	std::stringstream titleInput("key=k_" + tag);
	auto title = std::make_shared<CK3::Title>(titleInput, ruler->getID(), commonItems::Color::Factory());
	title->setHolder(ruler);
	auto country = std::make_shared<EU5::Country>(tag);
	country->setSourceTitle(title);
	return country;
}

std::shared_ptr<EU5::Character> findCharacter(const std::vector<std::shared_ptr<EU5::Character>>& characters, const std::string& key)
{
	for (const auto& character: characters)
		if (character->getKey() == key)
			return character;
	return nullptr;
}
} // namespace

TEST(EU5World_CharacterManagerTests, aRulersParentsAndLivingChildrenComeAlong)
{
	// King Alfonso of Castile, son of the late Sancho and of Maria. His son Fernando lives, his son Enrique died young, and his son
	// Pedro rules Portugal. Nobody else of the court comes along.
	std::stringstream input;
	input << "1={ first_name=\"Sancho\" birth=1250.1.1 family_data={ child={ 10 } } dead_data={ date=1295.4.25 } }\n";
	input << "2={ first_name=\"Maria\" birth=1260.1.1 female=yes family_data={ child={ 10 } } }\n";
	input << "10={ first_name=\"Alfonso\" birth=1285.1.1 family_data={ child={ 20 21 22 } } }\n";
	input << "20={ first_name=\"Fernando\" birth=1310.1.1 }\n";
	input << "21={ first_name=\"Enrique\" birth=1312.1.1 dead_data={ date=1315.1.1 } }\n";
	input << "22={ first_name=\"Pedro\" birth=1305.1.1 }\n";
	input << "30={ first_name=\"Courtier\" birth=1290.1.1 }\n";
	CK3::CharacterManager ck3Characters;
	ck3Characters.loadCharacters(input);
	const std::map<std::string, std::shared_ptr<EU5::Country>> countries{{"CAS", makeRealm("CAS", ck3Characters.getCharacter(10))},
		 {"POR", makeRealm("POR", ck3Characters.getCharacter(22))}};

	EU5::CultureManager cultureManager;
	const mappers::TraitMapper traitMapper;
	const EU5::RegionManager regionManager;
	const EU5::EU5LocalizationLoader localizations;
	EU5::CharacterManager characterManager;
	characterManager.importRulers(countries, cultureManager, traitMapper, regionManager, localizations, date("1326.1.1"), date("1326.1.1"));
	characterManager.importFamilies(countries, ck3Characters, cultureManager, traitMapper, regionManager, localizations, date("1326.1.1"), date("1326.1.1"));

	std::vector<std::string> keys;
	for (const auto& character: characterManager.getCharacters())
		keys.emplace_back(character->getKey());
	EXPECT_THAT(keys, testing::UnorderedElementsAre("ck3_1", "ck3_2", "ck3_10", "ck3_20", "ck3_22"));

	const auto& sancho = findCharacter(characterManager.getCharacters(), "ck3_1");
	ASSERT_TRUE(sancho);
	EXPECT_EQ(date("1295.4.25"), sancho->getDetails().deathDate);
	const auto& alfonso = findCharacter(characterManager.getCharacters(), "ck3_10");
	ASSERT_TRUE(alfonso);
	EXPECT_EQ("ck3_1", alfonso->getDetails().father);
	EXPECT_EQ("ck3_2", alfonso->getDetails().mother);
	EXPECT_EQ("ck3_10", findCharacter(characterManager.getCharacters(), "ck3_20")->getDetails().father);
	const auto& pedro = findCharacter(characterManager.getCharacters(), "ck3_22");
	EXPECT_EQ("ck3_10", pedro->getDetails().father);
	EXPECT_EQ("POR", pedro->getDetails().tag); // he came as Portugal's king, not as Castile's prince.
}

TEST(EU5World_CharacterManagerTests, parentsAreWrittenBeforeTheirChildren)
{
	const auto son = std::make_shared<EU5::Character>("son");
	son->getDetails().father = "father";
	const auto father = std::make_shared<EU5::Character>("father");
	father->getDetails().mother = "grandmother";
	const auto grandmother = std::make_shared<EU5::Character>("grandmother");
	const auto stranger = std::make_shared<EU5::Character>("stranger");
	stranger->getDetails().father = "somebody_not_here";

	std::vector<std::string> keys;
	for (const auto& character: EU5::CharacterManager::orderParentsFirst({son, stranger, father, grandmother}))
		keys.emplace_back(character->getKey());

	EXPECT_THAT(keys, testing::ElementsAre("grandmother", "father", "son", "stranger"));
}

TEST(EU5World_CharacterManagerTests, ownGrandfathersDoNotLoopForever)
{
	const auto first = std::make_shared<EU5::Character>("first");
	first->getDetails().father = "second";
	const auto second = std::make_shared<EU5::Character>("second");
	second->getDetails().father = "first";

	EXPECT_EQ(2, EU5::CharacterManager::orderParentsFirst({first, second}).size());
}

TEST(EU5World_CharacterManagerTests, rulerTraitsComeWithTheYearsOfTheReign)
{
	EXPECT_EQ(0, EU5::CharacterManager::rulerTraitSlots(date("1326.6.1"), date("1327.1.1")));
	EXPECT_EQ(1, EU5::CharacterManager::rulerTraitSlots(date("1320.1.1"), date("1327.1.1")));
	EXPECT_EQ(2, EU5::CharacterManager::rulerTraitSlots(date("1310.1.1"), date("1327.1.1")));
	EXPECT_EQ(3, EU5::CharacterManager::rulerTraitSlots(date("1290.1.1"), date("1327.1.1")));
}

TEST(EU5World_CharacterManagerTests, onlyTheRulerHasRulerTraitsAndThenAsManyAsTheReignAllows)
{
	// Alfonso has held Castile for twelve years: two traits of his three. His wife Maria is brave too, but she doesn't rule.
	std::stringstream input;
	input << "10={ first_name=\"Alfonso\" birth=1285.1.1 traits={ 0 1 2 } family_data={ primary_spouse=11 } }\n";
	input << "11={ first_name=\"Maria\" birth=1290.1.1 female=yes traits={ 0 } family_data={ primary_spouse=10 } }\n";
	CK3::CharacterManager ck3Characters;
	ck3Characters.loadCharacters(input);
	ck3Characters.getCharacter(10)->setTraits({"brave", "just", "diligent"});
	ck3Characters.getCharacter(11)->setTraits({"brave"});
	ck3Characters.getCharacter(10)->setSpouse(ck3Characters.getCharacter(11));
	std::stringstream titleInput("key=k_castile date=1314.1.1");
	auto title = std::make_shared<CK3::Title>(titleInput, 1, commonItems::Color::Factory());
	title->setHolder(ck3Characters.getCharacter(10));
	auto castile = std::make_shared<EU5::Country>("CAS");
	castile->setSourceTitle(title);
	const std::map<std::string, std::shared_ptr<EU5::Country>> countries{{"CAS", castile}};

	std::stringstream traitRules("ruler = { conqueror = { brave = 5 } just_ruler = { just = 5 } industrious = { diligent = 3 } }");
	mappers::TraitMapper traitMapper;
	traitMapper.loadMappingRules(traitRules);
	EU5::CultureManager cultureManager;
	EU5::CharacterManager characterManager;
	characterManager.importRulers(countries, cultureManager, traitMapper, {}, {}, date("1326.1.1"), date("1326.1.1"));

	EXPECT_EQ(date("1314.1.1"), castile->getDetails().reignStart);
	EXPECT_THAT(findCharacter(characterManager.getCharacters(), "ck3_10")->getDetails().rulerTraits, testing::ElementsAre("conqueror", "just_ruler"));
	EXPECT_TRUE(findCharacter(characterManager.getCharacters(), "ck3_11")->getDetails().rulerTraits.empty());
}

TEST(EU5World_CharacterManagerTests, aReignMovesWithTheStartLikeBirthdays)
{
	// An Invictus king, born in year -20, crowned in year 1, saved in year 3 and started in 1337: crowned in 1335.
	EXPECT_EQ(date("1335.6.1"), EU5::CharacterManager::pickReignStart(date("1.6.1"), date("-20.1.1"), 1334, date("1337.4.1")));
}

TEST(EU5World_CharacterManagerTests, aReignStartsNoEarlierThanBirthAndBeforeTheGameStarts)
{
	// A broken save crowning a king before his birth; a title acquired after the date the game starts at.
	EXPECT_EQ(date("1300.1.1"), EU5::CharacterManager::pickReignStart(date("1290.1.1"), date("1300.1.1"), 0, date("1337.4.1")));
	EXPECT_EQ(date("1337.3.31"), EU5::CharacterManager::pickReignStart(date("1340.1.1"), date("1300.1.1"), 0, date("1337.4.1")));
	EXPECT_EQ(date("1337.3.31"), EU5::CharacterManager::pickReignStart(date("1337.4.1"), date("1300.1.1"), 0, date("1337.4.1"))); // crowned today
}

TEST(EU5World_CharacterManagerTests, datesMoveByTheYearsBetweenTheSaveAndTheStart)
{
	EXPECT_EQ(137, EU5::CharacterManager::yearShift(date("1200.6.1"), date("1337.4.1"))); // an early save: forward
	EXPECT_EQ(-63, EU5::CharacterManager::yearShift(date("1400.6.1"), date("1337.4.1"))); // a late save: back
	EXPECT_EQ(0, EU5::CharacterManager::yearShift(date("1400.6.1"), date("1400.6.1")));	  // started on the save's date: not at all
}

TEST(EU5World_CharacterManagerTests, aSaveFromAfterTheStartKeepsEveryonesAge)
{
	// A save from 1400 started in 1337. King Alfonso, 30, has ruled Castile for ten years; his son Fernando is 5; his father
	// Sancho died twenty years ago. Everyone moves back 63 years: nobody is a child who wasn't, or born after the game starts.
	std::stringstream input;
	input << "1={ first_name=\"Sancho\" birth=1340.1.1 family_data={ child={ 10 } } dead_data={ date=1380.4.25 } }\n";
	input << "10={ first_name=\"Alfonso\" birth=1370.1.1 family_data={ child={ 20 } } }\n";
	input << "20={ first_name=\"Fernando\" birth=1395.1.1 }\n";
	CK3::CharacterManager ck3Characters;
	ck3Characters.loadCharacters(input);
	std::stringstream titleInput("key=k_castile date=1390.1.1");
	auto title = std::make_shared<CK3::Title>(titleInput, 1, commonItems::Color::Factory());
	title->setHolder(ck3Characters.getCharacter(10));
	auto castile = std::make_shared<EU5::Country>("CAS");
	castile->setSourceTitle(title);
	const std::map<std::string, std::shared_ptr<EU5::Country>> countries{{"CAS", castile}};

	EU5::CultureManager cultureManager;
	const mappers::TraitMapper traitMapper;
	EU5::CharacterManager characterManager;
	characterManager.importRulers(countries, cultureManager, traitMapper, {}, {}, date("1400.6.1"), date("1337.4.1"));
	characterManager.importFamilies(countries, ck3Characters, cultureManager, traitMapper, {}, {}, date("1400.6.1"), date("1337.4.1"));

	EXPECT_EQ(date("1307.1.1"), findCharacter(characterManager.getCharacters(), "ck3_10")->getDetails().birthDate);
	EXPECT_EQ(date("1327.1.1"), castile->getDetails().reignStart);
	EXPECT_EQ(date("1332.1.1"), findCharacter(characterManager.getCharacters(), "ck3_20")->getDetails().birthDate);
	EXPECT_EQ(date("1277.1.1"), findCharacter(characterManager.getCharacters(), "ck3_1")->getDetails().birthDate);
	EXPECT_EQ(date("1317.4.25"), findCharacter(characterManager.getCharacters(), "ck3_1")->getDetails().deathDate);
}

TEST(EU5World_CharacterManagerTests, nobodyIsBornOrDiesAfterTheGameStarts)
{
	// A 1400.6.1 save started on 1337.4.1: a baby of 1400.5.1 would be born on 1337.5.1, a month into the game. Born the day
	// before it starts instead. The same for one who died last month, and for an early save started late.
	EXPECT_EQ(date("1337.3.31"), EU5::CharacterManager::shiftBeforeStart(date("1400.5.1"), -63, date("1337.4.1")));
	EXPECT_EQ(date("1337.3.31"), EU5::CharacterManager::shiftBeforeStart(date("1200.5.1"), 137, date("1337.4.1")));
	EXPECT_EQ(date("1337.2.1"), EU5::CharacterManager::shiftBeforeStart(date("1400.2.1"), -63, date("1337.4.1"))); // earlier ones move as they are
}
