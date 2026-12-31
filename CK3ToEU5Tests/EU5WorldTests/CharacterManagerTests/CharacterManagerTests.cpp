#include "CK3LocalizationLoader/CK3LocalizationLoader.h"
#include "CharacterManager/CK3Character.h"
#include "CharacterManager/CK3CharacterManager.h"
#include "CharacterManager/CharacterManager.h"
#include "CoatOfArmsManager/CK3CoatOfArms.h"
#include "Color.h"
#include "CountryManager/EU5Country.h"
#include "CultureManager/CK3Culture.h"
#include "DynastyManager/CK3Dynasty.h"
#include "DynastyManager/CK3House.h"
#include "HeirSelectionLoader/HeirSelectionLoader.h"
#include "ReligionManager/CK3Faith.h"
#include "ReligionManager/CK3Rite.h"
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

namespace
{
// Castile and Aragon, each with a king, and Castile with an heir. The save's marriages are linked as the converter links them.
class CastileAndAragon
{
  public:
	CastileAndAragon(const std::string& family, const long long heirID)
	{
		std::stringstream input(family);
		ck3Characters.loadCharacters(input);
		ck3Characters.linkCharacters();
		const auto castile = makeRealm("CAS", ck3Characters.getCharacter(10));
		castile->getSourceTitle()->setHeirs({ck3Characters.getCharacter(heirID)});
		const std::map<std::string, std::shared_ptr<EU5::Country>> countries{{"ARA", makeRealm("ARA", ck3Characters.getCharacter(50))}, {"CAS", castile}};

		EU5::CultureManager cultureManager;
		const mappers::TraitMapper traitMapper;
		characterManager.importRulers(countries, cultureManager, traitMapper, {}, {}, date("1326.1.1"), date("1326.1.1"));
		characterManager.importFamilies(countries, ck3Characters, cultureManager, traitMapper, {}, {}, date("1326.1.1"), date("1326.1.1"));
	}

	[[nodiscard]] bool hasCharacter(const std::string& key) const { return findCharacter(characterManager.getCharacters(), key) != nullptr; }
	[[nodiscard]] const EU5::CharacterDetails& getDetails(const std::string& key) const
	{
		return findCharacter(characterManager.getCharacters(), key)->getDetails();
	}

  private:
	CK3::CharacterManager ck3Characters;
	EU5::CharacterManager characterManager;
};
} // namespace

TEST(EU5World_CharacterManagerTests, anHeirsWifeAndLivingChildrenComeAlong)
{
	// Fernando, heir of Castile, is married to Leonor, a daughter of the king of Aragon. Their son Juan lives, their daughter Blanca
	// died young.
	std::string family = "10={ first_name=\"Alfonso\" birth=1265.1.1 family_data={ child={ 20 } } }\n";
	family += "20={ first_name=\"Fernando\" birth=1285.1.1 family_data={ primary_spouse=51 child={ 30 31 } } }\n";
	family += "30={ first_name=\"Juan\" birth=1310.1.1 }\n";
	family += "31={ first_name=\"Blanca\" birth=1312.1.1 female=yes dead_data={ date=1315.1.1 } }\n";
	family += "50={ first_name=\"Jaime\" birth=1267.1.1 family_data={ child={ 51 } } }\n";
	family += "51={ first_name=\"Leonor\" birth=1287.1.1 female=yes family_data={ primary_spouse=20 child={ 30 31 } } }\n";
	const CastileAndAragon realms(family, 20);

	ASSERT_TRUE(realms.hasCharacter("ck3_51"));
	EXPECT_EQ("ck3_51", realms.getDetails("ck3_20").spouse);
	EXPECT_EQ("ck3_20", realms.getDetails("ck3_51").spouse);
	EXPECT_EQ("CAS", realms.getDetails("ck3_51").tag);			// she lives with her husband,
	EXPECT_EQ("ck3_50", realms.getDetails("ck3_51").father); // but her father is still her father.

	ASSERT_TRUE(realms.hasCharacter("ck3_30"));
	EXPECT_EQ("ck3_20", realms.getDetails("ck3_30").father);
	EXPECT_EQ("ck3_51", realms.getDetails("ck3_30").mother);
	EXPECT_FALSE(realms.hasCharacter("ck3_31"));
}

TEST(EU5World_CharacterManagerTests, aGrandsonWhoInheritsIsTiedToTheRulerByHisLateFather)
{
	std::string family = "10={ first_name=\"Alfonso\" birth=1265.1.1 family_data={ child={ 20 } } }\n";
	family += "20={ first_name=\"Fernando\" birth=1285.1.1 family_data={ child={ 30 } } dead_data={ date=1320.1.1 } }\n";
	family += "30={ first_name=\"Juan\" birth=1310.1.1 }\n";
	family += "50={ first_name=\"Jaime\" birth=1267.1.1 }\n";
	const CastileAndAragon realms(family, 30);

	EXPECT_EQ("ck3_20", realms.getDetails("ck3_30").father);
	ASSERT_TRUE(realms.hasCharacter("ck3_20"));
	EXPECT_EQ(date("1320.1.1"), realms.getDetails("ck3_20").deathDate);
	EXPECT_EQ("ck3_10", realms.getDetails("ck3_20").father);
}

TEST(EU5World_CharacterManagerTests, anHeiressDoesNotTakeAHusbandFromHisFirstWife)
{
	// Isabel, heiress of Castile, is the second wife of the king of Aragon. EU5 has room for one wife, and that is Constanza.
	std::string family = "10={ first_name=\"Alfonso\" birth=1265.1.1 family_data={ child={ 20 } } }\n";
	family += "20={ first_name=\"Isabel\" birth=1290.1.1 female=yes family_data={ primary_spouse=50 } }\n";
	family += "50={ first_name=\"Jaime\" birth=1267.1.1 family_data={ primary_spouse=51 } }\n";
	family += "51={ first_name=\"Constanza\" birth=1270.1.1 female=yes family_data={ primary_spouse=50 } }\n";
	const CastileAndAragon realms(family, 20);

	EXPECT_EQ("", realms.getDetails("ck3_20").spouse);
	EXPECT_EQ("ck3_51", realms.getDetails("ck3_50").spouse);
	EXPECT_EQ("ck3_50", realms.getDetails("ck3_51").spouse);
}

TEST(EU5World_CharacterManagerTests, familyBranchesComeAlongWhole)
{
	// Alfonso of Castile has a brother Felipe, whose late son Sancho left a daughter, Teresa. Sancho's brother Enrique died childless.
	// Alfonso's younger son Pedro is married to Maria, and has a son, Diego. A cousin of Alfonso's is too far off.
	std::string family = "1={ first_name=\"Fernando\" birth=1240.1.1 family_data={ child={ 10 11 } } dead_data={ date=1295.1.1 } }\n";
	family += "2={ first_name=\"Cousin\" birth=1265.1.1 }\n";
	family += "10={ first_name=\"Alfonso\" birth=1265.1.1 family_data={ child={ 20 21 } } }\n";
	family += "11={ first_name=\"Felipe\" birth=1267.1.1 family_data={ child={ 24 25 } } }\n";
	family += "20={ first_name=\"Juan\" birth=1285.1.1 }\n";
	family += "21={ first_name=\"Pedro\" birth=1287.1.1 family_data={ primary_spouse=22 child={ 30 } } }\n";
	family += "22={ first_name=\"Maria\" birth=1289.1.1 female=yes family_data={ primary_spouse=21 child={ 30 } } }\n";
	family += "24={ first_name=\"Sancho\" birth=1287.1.1 family_data={ child={ 31 } } dead_data={ date=1320.1.1 } }\n";
	family += "25={ first_name=\"Enrique\" birth=1289.1.1 dead_data={ date=1320.1.1 } }\n";
	family += "30={ first_name=\"Diego\" birth=1310.1.1 }\n";
	family += "31={ first_name=\"Teresa\" birth=1312.1.1 female=yes }\n";
	family += "50={ first_name=\"Jaime\" birth=1267.1.1 }\n";
	const CastileAndAragon realms(family, 20);

	for (const auto& key: {"ck3_11", "ck3_21", "ck3_22", "ck3_24", "ck3_30", "ck3_31"})
	{
		ASSERT_TRUE(realms.hasCharacter(key)) << key;
		EXPECT_EQ("CAS", realms.getDetails(key).tag) << key;
	}
	EXPECT_EQ("ck3_22", realms.getDetails("ck3_21").spouse);
	EXPECT_EQ("ck3_21", realms.getDetails("ck3_22").spouse);
	EXPECT_EQ("ck3_24", realms.getDetails("ck3_31").father);
	EXPECT_EQ("ck3_11", realms.getDetails("ck3_24").father);
	EXPECT_FALSE(realms.hasCharacter("ck3_2"));
	EXPECT_FALSE(realms.hasCharacter("ck3_25"));
}

TEST(EU5World_CharacterManagerTests, familiesMarriedIntoEachOtherKeepTheirOwn)
{
	// Leonor of Aragon is married to Pedro of Castile. Their son Diego is of Castile's house (1), so he is Castile's, though Aragon's
	// king is his grandfather as well.
	std::string family = "10={ first_name=\"Alfonso\" birth=1265.1.1 dynasty_house=1 family_data={ child={ 20 21 } } }\n";
	family += "20={ first_name=\"Juan\" birth=1285.1.1 dynasty_house=1 }\n";
	family += "21={ first_name=\"Pedro\" birth=1287.1.1 dynasty_house=1 family_data={ primary_spouse=51 child={ 30 } } }\n";
	family += "30={ first_name=\"Diego\" birth=1310.1.1 dynasty_house=1 }\n";
	family += "50={ first_name=\"Jaime\" birth=1267.1.1 dynasty_house=2 family_data={ child={ 51 } } }\n";
	family += "51={ first_name=\"Leonor\" birth=1289.1.1 female=yes dynasty_house=2 family_data={ primary_spouse=21 child={ 30 } } }\n";
	const CastileAndAragon realms(family, 20);

	EXPECT_EQ("CAS", realms.getDetails("ck3_30").tag);
	EXPECT_EQ("ARA", realms.getDetails("ck3_51").tag);
	EXPECT_EQ("ck3_51", realms.getDetails("ck3_21").spouse);
	EXPECT_EQ("ck3_21", realms.getDetails("ck3_51").spouse);
}

TEST(EU5World_CharacterManagerTests, aKingsGrandchildrenBelongToTheSonWhoRulesAbroad)
{
	// Jaime of Aragon is Alfonso of Castile's father; Alfonso's daughter Isabel is Castile's.
	std::string family = "50={ first_name=\"Jaime\" birth=1245.1.1 dynasty_house=2 family_data={ child={ 10 } } }\n";
	family += "10={ first_name=\"Alfonso\" birth=1265.1.1 dynasty_house=2 family_data={ child={ 20 21 } } }\n";
	family += "20={ first_name=\"Juan\" birth=1285.1.1 dynasty_house=2 }\n";
	family += "21={ first_name=\"Isabel\" birth=1287.1.1 female=yes dynasty_house=2 }\n";
	const CastileAndAragon realms(family, 20);

	EXPECT_EQ("CAS", realms.getDetails("ck3_21").tag);
}

TEST(EU5World_CharacterManagerTests, ownAncestorsDoNotLoopForever)
{
	std::string family = "10={ first_name=\"Alfonso\" birth=1265.1.1 family_data={ child={ 20 21 } } }\n";
	family += "20={ first_name=\"Juan\" birth=1285.1.1 }\n";
	family += "21={ first_name=\"Pedro\" birth=1287.1.1 family_data={ child={ 22 } } }\n";
	family += "22={ first_name=\"Diego\" birth=1288.1.1 family_data={ child={ 21 } } }\n";
	family += "50={ first_name=\"Jaime\" birth=1267.1.1 }\n";
	const CastileAndAragon realms(family, 20);

	EXPECT_TRUE(realms.hasCharacter("ck3_21"));
	EXPECT_TRUE(realms.hasCharacter("ck3_22"));
}

namespace
{
EU5::HeirSelectionLoader prepareHeirSelections()
{
	const std::string older = "add = { desc = \"HEIR_SELECTION_OLDER_HEIR_DESC\" value = character_age } ";
	const std::string younger = "add = { desc = \"HEIR_SELECTION_YOUNGER_HEIR_DESC\" value = 100 subtract = character_age } ";
	const std::string male = "add = { desc = \"HEIR_SELECTION_MALE_DESC\" if = { limit = { is_female = no } value = 100 } } ";
	const std::string family = "allow_children = yes traverse_family_tree = yes ";
	std::stringstream input;
	input << "cognatic_primogeniture = { allow_female = yes " << family << "sibling_score = { " << male << older << "} }\n";
	input << "absolute_cognatic_primogeniture = { allow_female = yes " << family << "sibling_score = { " << older << "} }\n";
	input << "salic_law = { allow_female = no " << family << "sibling_score = { " << male << older << "} }\n";
	input << "youngest_son_of_ruler = { allow_female = no " << family << "sibling_score = { " << male << younger << "} }\n";
	input << "elective_succession = { use_election = yes allow_female = yes calc = { " << older << "} }\n";
	EU5::HeirSelectionLoader loader;
	loader.loadHeirSelections(input);
	return loader;
}

// King Alfonso (10) of Castile with the children, or the rest of the family, a test gives him. His father is Sancho (1).
class Castile
{
  public:
	Castile(const std::string& heirSelection, const std::string& childrenIDs, const std::string& family, const long long heirID)
	{
		std::stringstream input;
		input << "1={ first_name=\"Sancho\" birth=1250.1.1 family_data={ child={ 10 11 } } dead_data={ date=1295.4.25 } }\n";
		input << "10={ first_name=\"Alfonso\" birth=1285.1.1 family_data={ child={ " << childrenIDs << " } } }\n";
		input << family;
		ck3Characters.loadCharacters(input);
		castile = makeRealm("CAS", ck3Characters.getCharacter(10));
		castile->getSourceTitle()->setHeirs({ck3Characters.getCharacter(heirID)});
		castile->getDetails().heirSelection = heirSelection;
		countries.emplace("CAS", castile);
	}

	void addPortugal(const long long rulerID)
	{
		const auto& ruler = ck3Characters.getCharacter(rulerID);
		const auto portugal = makeRealm("POR", ruler);
		ruler->getDomain()->setDomain({portugal->getSourceTitle()});
		countries.emplace("POR", portugal);
	}

	// The heir we write into the country's setup, or nothing where EU5 is to find it.
	std::string getDesignatedHeir()
	{
		EU5::CultureManager cultureManager;
		const mappers::TraitMapper traitMapper;
		characterManager.importRulers(countries, cultureManager, traitMapper, {}, {}, date("1326.1.1"), date("1326.1.1"));
		characterManager.importFamilies(countries, ck3Characters, cultureManager, traitMapper, {}, {}, date("1326.1.1"), date("1326.1.1"));
		characterManager.undesignateHeirs(countries, prepareHeirSelections());
		return castile->getDetails().heir;
	}

	[[nodiscard]] bool hasCharacter(const std::string& key) const { return findCharacter(characterManager.getCharacters(), key) != nullptr; }

  private:
	CK3::CharacterManager ck3Characters;
	EU5::CharacterManager characterManager;
	std::shared_ptr<EU5::Country> castile;
	std::map<std::string, std::shared_ptr<EU5::Country>> countries;
};

const std::string isabel = "20={ first_name=\"Isabel\" birth=1308.1.1 female=yes }\n";
const std::string fernando = "21={ first_name=\"Fernando\" birth=1310.1.1 }\n";
const std::string pedro = "22={ first_name=\"Pedro\" birth=1312.1.1 }\n";
} // namespace

TEST(EU5World_CharacterManagerTests, anOnlyDaughterInheritsUntilASonIsBorn)
{
	// Were she designated, she would inherit before any brother born later.
	Castile castile("cognatic_primogeniture", "20", isabel, 20);

	EXPECT_EQ("", castile.getDesignatedHeir());
	EXPECT_TRUE(castile.hasCharacter("ck3_20")); // She comes along all the same.
}

TEST(EU5World_CharacterManagerTests, heirsPutBeforeTheRightfulOneAreDesignated)
{
	// A daughter before her brother, and a younger son before the elder.
	EXPECT_EQ("ck3_20", Castile("cognatic_primogeniture", "20 21", isabel + fernando, 20).getDesignatedHeir());
	EXPECT_EQ("ck3_22", Castile("cognatic_primogeniture", "21 22", fernando + pedro, 22).getDesignatedHeir());
}

TEST(EU5World_CharacterManagerTests, aDeadBrotherIsNoRival)
{
	const std::string enrique = "23={ first_name=\"Enrique\" birth=1306.1.1 dead_data={ date=1315.1.1 } }\n";

	EXPECT_EQ("", Castile("cognatic_primogeniture", "23 21", enrique + fernando, 21).getDesignatedHeir());
}

TEST(EU5World_CharacterManagerTests, theLawDecidesBetweenAnElderSisterAndHerBrother)
{
	EXPECT_EQ("", Castile("cognatic_primogeniture", "20 21", isabel + fernando, 21).getDesignatedHeir());
	EXPECT_EQ("ck3_21", Castile("absolute_cognatic_primogeniture", "20 21", isabel + fernando, 21).getDesignatedHeir());
	EXPECT_EQ("", Castile("absolute_cognatic_primogeniture", "20 21", isabel + fernando, 20).getDesignatedHeir());
	EXPECT_EQ("ck3_20", Castile("salic_law", "20", isabel, 20).getDesignatedHeir()); // EU5 would never pick her.
}

TEST(EU5World_CharacterManagerTests, theYoungestSonInheritsWhereTheLawSaysSo)
{
	EXPECT_EQ("", Castile("youngest_son_of_ruler", "21 22", fernando + pedro, 22).getDesignatedHeir());
	EXPECT_EQ("ck3_21", Castile("youngest_son_of_ruler", "21 22", fernando + pedro, 21).getDesignatedHeir());
}

TEST(EU5World_CharacterManagerTests, heirsEU5MightNotPickAreDesignated)
{
	const std::string juan = "11={ first_name=\"Juan\" birth=1288.1.1 }\n";
	const std::string twin = "24={ first_name=\"Felipe\" birth=1310.1.1 }\n";

	EXPECT_EQ("ck3_11", Castile("cognatic_primogeniture", "", juan, 11).getDesignatedHeir());						 // the ruler's brother
	EXPECT_EQ("ck3_21", Castile("elective_succession", "21", fernando, 21).getDesignatedHeir());					 // elected
	EXPECT_EQ("ck3_21", Castile("", "21", fernando, 21).getDesignatedHeir());											 // who knows how they inherit
	EXPECT_EQ("ck3_21", Castile("some_mods_law", "21", fernando, 21).getDesignatedHeir());							 // same
	EXPECT_EQ("ck3_21", Castile("cognatic_primogeniture", "21 24", fernando + twin, 21).getDesignatedHeir()); // one of twins
}

TEST(EU5World_CharacterManagerTests, anHeirWhoRulesAbroadIsDesignated)
{
	const std::string pedroOfPortugal = "22={ first_name=\"Pedro\" birth=1305.1.1 landed_data={ government=feudal_government } }\n";
	Castile castile("cognatic_primogeniture", "22", pedroOfPortugal, 22);
	castile.addPortugal(22);

	EXPECT_EQ("ck3_22", castile.getDesignatedHeir());
}

TEST(EU5World_CharacterManagerTests, anHeirOfAnotherReligionIsDesignated)
{
	std::stringstream faithInput("tag=\"catholic\"");
	const auto faith = std::make_shared<CK3::Faith>(faithInput, 1, commonItems::Color::Factory());
	std::stringstream riteInput("rite_type=roman_rite");
	const auto rite = std::make_shared<CK3::Rite>(riteInput, 0, commonItems::Color::Factory());
	rite->setFaith(faith);
	std::stringstream religionRules("link = { eu5 = catholic ck3 = catholic }");
	mappers::ReligionMapper religionMapper;
	religionMapper.loadMappingRules(religionRules);
	EU5::CultureManager cultureManager;
	cultureManager.loadMappers({}, religionMapper, {}, {});

	std::stringstream input;
	input << "10={ first_name=\"Alfonso\" birth=1285.1.1 family_data={ child={ 21 } } }\n" << fernando;
	CK3::CharacterManager ck3Characters;
	ck3Characters.loadCharacters(input);
	ck3Characters.getCharacter(21)->setRite(rite); // Fernando is Catholic, his father's Granada is not.
	const auto granada = makeRealm("GRA", ck3Characters.getCharacter(10));
	granada->getSourceTitle()->setHeirs({ck3Characters.getCharacter(21)});
	granada->getDetails().heirSelection = "cognatic_primogeniture";
	granada->getDetails().religion = "sunni";
	const std::map<std::string, std::shared_ptr<EU5::Country>> countries{{"GRA", granada}};

	const mappers::TraitMapper traitMapper;
	EU5::CharacterManager characterManager;
	characterManager.importRulers(countries, cultureManager, traitMapper, {}, {}, date("1326.1.1"), date("1326.1.1"));
	characterManager.importFamilies(countries, ck3Characters, cultureManager, traitMapper, {}, {}, date("1326.1.1"), date("1326.1.1"));
	characterManager.undesignateHeirs(countries, prepareHeirSelections());

	EXPECT_EQ("ck3_21", granada->getDetails().heir);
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

TEST(EU5World_CharacterManagerTests, regnalNumbersCountEarlierHoldersOfTheName)
{
	// Erik, Knut, Erik, Erik again (one man, twice), Sverker, Erik: the last is the third Erik, not the fourth.
	EXPECT_THAT(EU5::CharacterManager::pickRegnalNumbers(
						 {{1, "name_eric"}, {2, "name_canute"}, {3, "name_eric"}, {3, "name_eric"}, {4, "name_sverker"}, {5, "name_eric"}}),
		 testing::ElementsAre(1, 1, 2, 2, 1, 3));
}

TEST(EU5World_CharacterManagerTests, onlyMonarchiesAndTheocraciesNumberTheirRulers)
{
	EXPECT_TRUE(EU5::CharacterManager::usesRegnalNumbers("monarchy"));
	EXPECT_TRUE(EU5::CharacterManager::usesRegnalNumbers("theocracy"));
	EXPECT_FALSE(EU5::CharacterManager::usesRegnalNumbers("republic"));
	EXPECT_FALSE(EU5::CharacterManager::usesRegnalNumbers("tribe"));
	EXPECT_FALSE(EU5::CharacterManager::usesRegnalNumbers("steppe_horde"));
}

namespace
{
std::shared_ptr<EU5::Country> makeRealmWithHistory(const std::string& tag,
	 const std::string& governmentType,
	 const CK3::CharacterManager& ck3Characters,
	 const std::vector<std::pair<date, long long>>& history,
	 const long long rulerID)
{
	std::stringstream titleInput("key=k_" + tag + " date=1300.1.1");
	auto title = std::make_shared<CK3::Title>(titleInput, rulerID, commonItems::Color::Factory());
	std::vector<std::pair<date, std::shared_ptr<CK3::Character>>> linkedHistory;
	for (const auto& [theDate, holderID]: history)
		linkedHistory.emplace_back(theDate, ck3Characters.getCharacter(holderID)); // nullptr for the lost and the destroyed
	title->setHolderHistory(linkedHistory);
	title->setHolder(ck3Characters.getCharacter(rulerID));
	auto country = std::make_shared<EU5::Country>(tag);
	country->setSourceTitle(title);
	country->getDetails().governmentType = governmentType;
	return country;
}
} // namespace

TEST(EU5World_CharacterManagerTests, kingsAreNumberedByTheirTitlesHistory)
{
	// Sweden: Erik, Knut, a king lost to the save, Erik, and now Erik again, the third Erik we know of. Novgorod, a republic,
	// had two Yaroslavs as well, but republics don't number their posadniks.
	std::stringstream input;
	input << "1={ first_name=\"Erik\" dead_data={ date=1200.1.1 } }\n";
	input << "2={ first_name=\"Knut\" dead_data={ date=1210.1.1 } }\n";
	input << "3={ first_name=\"Erik\" dead_data={ date=1250.1.1 } }\n";
	input << "4={ first_name=\"Erik\" }\n";
	input << "10={ first_name=\"Yaroslav\" dead_data={ date=1250.1.1 } }\n";
	input << "11={ first_name=\"Yaroslav\" }\n";
	CK3::CharacterManager ck3Characters;
	ck3Characters.loadCharacters(input);
	const std::map<std::string, std::shared_ptr<EU5::Country>> countries{
		 {"SWE",
			  makeRealmWithHistory("SWE",
					"monarchy",
					ck3Characters,
					{{date("1180.1.1"), 1}, {date("1200.1.1"), 2}, {date("1210.1.1"), 99}, {date("1222.1.1"), 3}, {date("1250.1.1"), 4}},
					4)},
		 {"NOV", makeRealmWithHistory("NOV", "republic", ck3Characters, {{date("1230.1.1"), 10}, {date("1250.1.1"), 11}}, 11)}};

	std::stringstream eu5Loc;
	eu5Loc << "l_english:\n name_erik: \"Erik\"\n";
	EU5::EU5LocalizationLoader eu5Localizations;
	eu5Localizations.loadLocalizations(eu5Loc);
	EU5::CultureManager cultureManager;
	const mappers::TraitMapper traitMapper;
	EU5::CharacterManager characterManager;
	characterManager.importRulers(countries, cultureManager, traitMapper, {}, eu5Localizations, date("1326.1.1"), date("1326.1.1"));
	characterManager.importRulerHistory(countries, cultureManager, traitMapper, {}, {}, eu5Localizations, date("1326.1.1"), date("1326.1.1"));

	const auto& sweden = countries.at("SWE")->getDetails();
	EXPECT_EQ(3, sweden.regnalNumber);
	EXPECT_THAT(sweden.regnalNumbers, testing::UnorderedElementsAre(testing::Pair("name_erik", 3), testing::Pair("ck3_name_knut", 1)));
	const auto& novgorod = countries.at("NOV")->getDetails();
	EXPECT_FALSE(novgorod.regnalNumber);
	EXPECT_TRUE(novgorod.regnalNumbers.empty());
}

TEST(EU5World_CharacterManagerTests, aTitleCreatedAnewEndsWithItsCurrentHolder)
{
	// Destroyed under Erik, created again by Knut, who isn't in the history yet; and Erik twice in a row is one reign.
	std::stringstream input;
	input << "1={ first_name=\"Erik\" }\n";
	input << "2={ first_name=\"Knut\" }\n";
	CK3::CharacterManager ck3Characters;
	ck3Characters.loadCharacters(input);
	std::stringstream titleInput("key=k_sweden date=1311.9.8");
	CK3::Title title(titleInput, 1, commonItems::Color::Factory());
	title.setHolderHistory({{date("1280.1.1"), ck3Characters.getCharacter(1)}, {date("1290.1.1"), ck3Characters.getCharacter(1)}, {date("1308.4.21"), nullptr}});
	title.setHolder(ck3Characters.getCharacter(2));

	const auto& reigns = EU5::CharacterManager::getReigns(title);

	ASSERT_EQ(3, reigns.size());
	EXPECT_EQ(date("1280.1.1"), reigns[0].first);
	EXPECT_EQ(1, reigns[0].second->getID());
	EXPECT_FALSE(reigns[1].second);
	EXPECT_EQ(date("1311.9.8"), reigns[2].first);
	EXPECT_EQ(2, reigns[2].second->getID());
}

TEST(EU5World_CharacterManagerTests, formerRulersComeAlongWithTheirReigns)
{
	// Sweden, saved in 1326 and started in 1337: Erik (1180-1200), Knut (1200-1210), someone lost to the save (1210-1222), Erik
	// the younger (1222-1240), the title destroyed until Knut's son Magnus took it up in 1245 and lost it to Birger in 1250.
	// Magnus came back in 1260 and reigns still. Everything moves eleven years on; the dead stay dead, and Birger, deposed, lives.
	std::stringstream input;
	input << "1={ first_name=\"Erik\" birth=1150.1.1 dead_data={ date=1200.1.1 } }\n";
	input << "2={ first_name=\"Knut\" birth=1170.1.1 dead_data={ date=1210.1.1 } }\n";
	input << "3={ first_name=\"Erik\" birth=1190.1.1 dead_data={ date=1240.1.1 } }\n";
	input << "4={ first_name=\"Magnus\" birth=1230.1.1 }\n";
	input << "5={ first_name=\"Birger\" birth=1220.1.1 }\n";
	CK3::CharacterManager ck3Characters;
	ck3Characters.loadCharacters(input);
	const std::map<std::string, std::shared_ptr<EU5::Country>> countries{{"SWE",
		 makeRealmWithHistory("SWE",
			  "monarchy",
			  ck3Characters,
			  {{date("1180.1.1"), 1},
					{date("1200.1.1"), 2},
					{date("1210.1.1"), 99},
					{date("1222.1.1"), 3},
					{date("1240.1.1"), 0},
					{date("1245.1.1"), 4},
					{date("1250.1.1"), 5},
					{date("1260.1.1"), 4}},
			  4)}};

	EU5::CultureManager cultureManager;
	const mappers::TraitMapper traitMapper;
	EU5::CharacterManager characterManager;
	characterManager.importRulers(countries, cultureManager, traitMapper, {}, {}, date("1326.1.1"), date("1337.4.1"));
	characterManager.importRulerHistory(countries, cultureManager, traitMapper, {}, {}, {}, date("1326.1.1"), date("1337.4.1"));

	std::vector<std::tuple<std::string, date, date, std::optional<int>>> terms;
	for (const auto& term: countries.at("SWE")->getDetails().pastRulerTerms)
		terms.emplace_back(term.character, term.startDate, term.endDate, term.regnalNumber);
	EXPECT_THAT(terms,
		 testing::ElementsAre(std::tuple("ck3_1", date("1191.1.1"), date("1211.1.1"), 1),
			  std::tuple("ck3_2", date("1211.1.1"), date("1221.1.1"), 1),
			  std::tuple("ck3_3", date("1233.1.1"), date("1251.1.1"), 2),
			  std::tuple("ck3_4", date("1256.1.1"), date("1261.1.1"), 1),
			  std::tuple("ck3_5", date("1261.1.1"), date("1271.1.1"), 1)));
	EXPECT_EQ(1, countries.at("SWE")->getDetails().regnalNumber); // Magnus is still the first Magnus.
	EXPECT_EQ(date("1211.1.1"), findCharacter(characterManager.getCharacters(), "ck3_1")->getDetails().deathDate);
	EXPECT_FALSE(findCharacter(characterManager.getCharacters(), "ck3_5")->getDetails().deathDate);
	EXPECT_EQ(5, characterManager.getCharacters().size());
}

TEST(EU5World_CharacterManagerTests, republicsKeepTheirPastRulersUnnumbered)
{
	std::stringstream input;
	input << "10={ first_name=\"Yaroslav\" birth=1200.1.1 dead_data={ date=1250.1.1 } }\n";
	input << "11={ first_name=\"Yaroslav\" birth=1220.1.1 }\n";
	CK3::CharacterManager ck3Characters;
	ck3Characters.loadCharacters(input);
	const std::map<std::string, std::shared_ptr<EU5::Country>> countries{
		 {"NOV", makeRealmWithHistory("NOV", "republic", ck3Characters, {{date("1230.1.1"), 10}, {date("1250.1.1"), 11}}, 11)}};

	EU5::CultureManager cultureManager;
	const mappers::TraitMapper traitMapper;
	EU5::CharacterManager characterManager;
	characterManager.importRulers(countries, cultureManager, traitMapper, {}, {}, date("1326.1.1"), date("1326.1.1"));
	characterManager.importRulerHistory(countries, cultureManager, traitMapper, {}, {}, {}, date("1326.1.1"), date("1326.1.1"));

	const auto& terms = countries.at("NOV")->getDetails().pastRulerTerms;
	ASSERT_EQ(1, terms.size());
	EXPECT_EQ("ck3_10", terms[0].character);
	EXPECT_FALSE(terms[0].regnalNumber);
}

TEST(EU5World_CharacterManagerTests, aReignOlderThanTheCalendarIsDropped)
{
	// A 1453 save started in 1337 moves everything back 116 years. A king of the year 50 would reign in the year -66.
	std::stringstream input;
	input << "1={ first_name=\"Ancient\" birth=20.1.1 dead_data={ date=90.1.1 } }\n";
	input << "2={ first_name=\"Recent\" birth=1400.1.1 }\n";
	CK3::CharacterManager ck3Characters;
	ck3Characters.loadCharacters(input);
	const std::map<std::string, std::shared_ptr<EU5::Country>> countries{
		 {"ROM", makeRealmWithHistory("ROM", "monarchy", ck3Characters, {{date("50.1.1"), 1}, {date("1440.1.1"), 2}}, 2)}};

	EU5::CultureManager cultureManager;
	const mappers::TraitMapper traitMapper;
	EU5::CharacterManager characterManager;
	characterManager.importRulers(countries, cultureManager, traitMapper, {}, {}, date("1453.1.1"), date("1337.4.1"));
	characterManager.importRulerHistory(countries, cultureManager, traitMapper, {}, {}, {}, date("1453.1.1"), date("1337.4.1"));

	EXPECT_TRUE(countries.at("ROM")->getDetails().pastRulerTerms.empty());
	EXPECT_EQ(1, characterManager.getCharacters().size());
}

TEST(EU5World_CharacterManagerTests, formerRulersBringNoCulturesAlongThatNobodyLivingHas)
{
	// The Khazar khagan of old would make a Khazar culture for himself alone. He is counted a Cuman, as the country is.
	std::stringstream languageRules("link = { eu5 = turkic_language ck3 = language_turkic }");
	mappers::LanguageMapper languageMapper;
	languageMapper.loadMappingRules(languageRules);
	std::stringstream heritageRules("link = { heritage = heritage_turkic eu5 = turkic_group }");
	mappers::HeritageMapper heritageMapper;
	heritageMapper.loadMappingRules(heritageRules);
	std::stringstream eu5Cultures("uyghur = { language = turkic_language tags = { turkic_gfx } culture_groups = { turkic_group } }");
	EU5::CultureLoader cultureLoader;
	cultureLoader.loadCultures(eu5Cultures, commonItems::Color::Factory());
	EU5::CultureManager cultureManager;
	cultureManager.loadMappers({}, {}, languageMapper, heritageMapper);
	cultureManager.loadEU5Cultures(cultureLoader);

	std::stringstream input;
	input << "1={ first_name=\"Bulan\" birth=700.1.1 dead_data={ date=760.1.1 } }\n";
	input << "2={ first_name=\"Konchak\" birth=1290.1.1 }\n";
	CK3::CharacterManager ck3Characters;
	ck3Characters.loadCharacters(input);
	std::stringstream khazarInput("culture_template=khazar name=khazar language=language_turkic heritage=heritage_turkic");
	ck3Characters.getCharacter(1)->setCulture(std::make_shared<CK3::Culture>(khazarInput, 3, commonItems::Color::Factory()));
	const auto& country = makeRealmWithHistory("CUM", "steppe_horde", ck3Characters, {{date("730.1.1"), 1}, {date("1320.1.1"), 2}}, 2);
	country->getDetails().capital = "sarkel";
	country->getDetails().culture = "cuman";
	const std::map<std::string, std::shared_ptr<EU5::Country>> countries{{"CUM", country}};

	const mappers::TraitMapper traitMapper;
	EU5::CharacterManager characterManager;
	characterManager.importRulers(countries, cultureManager, traitMapper, {}, {}, date("1326.1.1"), date("1326.1.1"));
	characterManager.importRulerHistory(countries, cultureManager, traitMapper, {}, {}, {}, date("1326.1.1"), date("1326.1.1"));

	EXPECT_EQ("cuman", findCharacter(characterManager.getCharacters(), "ck3_1")->getDetails().culture);
	EXPECT_TRUE(cultureManager.getNewCultures().empty());
}

TEST(EU5World_CharacterManagerTests, aReignOfNoDaysIsNoReign)
{
	// Carloman held the title in the morning and Pepin by the evening. Carloman still counts as a Carloman.
	std::stringstream input;
	input << "1={ first_name=\"Carloman\" birth=700.1.1 dead_data={ date=760.1.1 } }\n";
	input << "2={ first_name=\"Pepin\" birth=710.1.1 dead_data={ date=768.1.1 } }\n";
	input << "3={ first_name=\"Carloman\" birth=1290.1.1 }\n";
	CK3::CharacterManager ck3Characters;
	ck3Characters.loadCharacters(input);
	const std::map<std::string, std::shared_ptr<EU5::Country>> countries{
		 {"FRA", makeRealmWithHistory("FRA", "monarchy", ck3Characters, {{date("751.1.1"), 1}, {date("751.1.1"), 2}, {date("768.1.1"), 3}}, 3)}};

	EU5::CultureManager cultureManager;
	const mappers::TraitMapper traitMapper;
	EU5::CharacterManager characterManager;
	characterManager.importRulers(countries, cultureManager, traitMapper, {}, {}, date("1326.1.1"), date("1326.1.1"));
	characterManager.importRulerHistory(countries, cultureManager, traitMapper, {}, {}, {}, date("1326.1.1"), date("1326.1.1"));

	const auto& terms = countries.at("FRA")->getDetails().pastRulerTerms;
	ASSERT_EQ(1, terms.size());
	EXPECT_EQ("ck3_2", terms[0].character);
	EXPECT_EQ(2, countries.at("FRA")->getDetails().regnalNumber);
	EXPECT_FALSE(findCharacter(characterManager.getCharacters(), "ck3_1"));
}

TEST(EU5World_CharacterManagerTests, popesAreNumberedByTheNameTheyTook)
{
	// Guido reigned as John, Pietro as Sixtus, Lino as Zosimus, whom EU5 doesn't know; and Mats, pope now, is John again: John II.
	std::stringstream input;
	input << "1={ first_name=\"Guido\" regnal_name=\"Ioannes_regnal\" dead_data={ date=1290.1.1 } }\n";
	input << "2={ first_name=\"Pietro\" regnal_name=\"Sixtus\" dead_data={ date=1300.1.1 } }\n";
	input << "3={ first_name=\"Lino\" regnal_name=\"Zosimus_regnal\" dead_data={ date=1310.1.1 } }\n";
	input << "4={ first_name=\"Mats\" regnal_name=\"Ioannes_regnal\" }\n";
	CK3::CharacterManager ck3Characters;
	ck3Characters.loadCharacters(input);
	std::stringstream ck3Loc;
	ck3Loc << "l_english:\n Zosimus_regnal:0 \"Zosimus\"\n";
	std::stringstream ck3FrenchLoc;
	ck3FrenchLoc << "l_french:\n Zosimus_regnal:0 \"Zosime\"\n";
	CK3::LocalizationLoader ck3Localizations;
	ck3Localizations.loadLocalizations(ck3Loc);
	ck3Localizations.loadLocalizations(ck3FrenchLoc);
	ck3Characters.localizeRegnalNames(ck3Localizations);
	const std::map<std::string, std::shared_ptr<EU5::Country>> countries{{"PAP",
		 makeRealmWithHistory("PAP",
			  "theocracy",
			  ck3Characters,
			  {{date("1280.1.1"), 1}, {date("1290.1.1"), 2}, {date("1300.1.1"), 3}, {date("1310.1.1"), 4}},
			  4)}};

	std::stringstream eu5Loc;
	eu5Loc << "l_english:\n name_john: \"John\"\n name_sixtus: \"Sixtus\"\n";
	EU5::EU5LocalizationLoader eu5Localizations;
	eu5Localizations.loadLocalizations(eu5Loc);
	std::stringstream mapperInput("link = { eu5 = name_john ck3 = Ioannes_regnal }");
	mappers::RegnalNameMapper regnalNameMapper;
	regnalNameMapper.loadMappingRules(mapperInput);
	EU5::CultureManager cultureManager;
	const mappers::TraitMapper traitMapper;
	EU5::CharacterManager characterManager;
	characterManager.importRulers(countries, cultureManager, traitMapper, {}, eu5Localizations, date("1326.1.1"), date("1326.1.1"));
	characterManager.importRulerHistory(countries, cultureManager, traitMapper, regnalNameMapper, {}, eu5Localizations, date("1326.1.1"), date("1326.1.1"));

	const auto& papacy = countries.at("PAP")->getDetails();
	std::vector<std::pair<std::string, std::optional<int>>> pastPopes;
	for (const auto& term: papacy.pastRulerTerms)
		pastPopes.emplace_back(term.regnalName, term.regnalNumber);
	EXPECT_THAT(pastPopes, testing::ElementsAre(testing::Pair("name_john", 1), testing::Pair("name_sixtus", 1), testing::Pair("ck3_regnal_zosimus", 1)));
	EXPECT_EQ("name_john", papacy.regnalName);
	EXPECT_EQ(2, papacy.regnalNumber);
	EXPECT_THAT(papacy.regnalNumbers,
		 testing::UnorderedElementsAre(testing::Pair("name_john", 2), testing::Pair("name_sixtus", 1), testing::Pair("ck3_regnal_zosimus", 1)));
	EXPECT_THAT(characterManager.getLocalizations().at("ck3_regnal_zosimus"),
		 testing::UnorderedElementsAre(testing::Pair("english", "Zosimus"), testing::Pair("french", "Zosime")));
}

TEST(EU5World_CharacterManagerTests, aRegnalNameNobodyCanReadLeavesTheRulerTheirOwn)
{
	// Bob took a name with no localization anywhere. He stays Bob, and Bob I.
	std::stringstream input;
	input << "1={ first_name=\"Bob\" regnal_name=\"Nobody_regnal\" }\n";
	CK3::CharacterManager ck3Characters;
	ck3Characters.loadCharacters(input);
	const std::map<std::string, std::shared_ptr<EU5::Country>> countries{
		 {"PAP", makeRealmWithHistory("PAP", "theocracy", ck3Characters, {{date("1310.1.1"), 1}}, 1)}};

	EU5::CultureManager cultureManager;
	const mappers::TraitMapper traitMapper;
	EU5::CharacterManager characterManager;
	characterManager.importRulers(countries, cultureManager, traitMapper, {}, {}, date("1326.1.1"), date("1326.1.1"));
	characterManager.importRulerHistory(countries, cultureManager, traitMapper, {}, {}, {}, date("1326.1.1"), date("1326.1.1"));

	const auto& papacy = countries.at("PAP")->getDetails();
	EXPECT_TRUE(papacy.regnalName.empty());
	EXPECT_EQ(1, papacy.regnalNumber);
	EXPECT_THAT(papacy.regnalNumbers, testing::ElementsAre(testing::Pair("ck3_name_bob", 1)));
}

TEST(EU5World_CharacterManagerTests, nicknamesAreEU5sOwnWhereItHasThemAndOursElsewhere)
{
	// Five kings: the Great (EU5 knows the key), the Old (EU5 knows it as the_old), the Honest (EU5 doesn't; CK3 says it in two
	// languages), the Lord of Banamba (built on the fly; only the save's text has it), and one who never earned a nickname.
	std::stringstream input;
	input << "1={ first_name=\"Charles\" nickname=nick_the_great }\n";
	input << "2={ first_name=\"Gorm\" nickname=nick_the_old }\n";
	input << "3={ first_name=\"Bob\" nickname=nick_the_honest }\n";
	input << "4={ first_name=\"Kanafa\" nickname=nick_the_lord_of_realm nickname_text=\"the Lord of Banamba\" }\n";
	input << "5={ first_name=\"Plain\" }\n";
	CK3::CharacterManager ck3Characters;
	ck3Characters.loadCharacters(input);
	ck3Characters.getCharacter(3)->setNicknames({{"english", "the Honest"}, {"french", "le Franc"}});
	std::map<std::string, std::shared_ptr<EU5::Country>> countries;
	for (const auto& [tag, id]: std::vector<std::pair<std::string, long long>>{{"FRA", 1}, {"DAN", 2}, {"ENG", 3}, {"MAL", 4}, {"POR", 5}})
		countries.emplace(tag, makeRealm(tag, ck3Characters.getCharacter(id)));

	std::stringstream eu5Loc;
	eu5Loc << "l_english:\n nick_the_great: \"the Great\"\n the_old: \"the Old\"\n";
	EU5::EU5LocalizationLoader eu5Localizations;
	eu5Localizations.loadLocalizations(eu5Loc);
	std::stringstream nicknameRules("link = { eu5 = the_old ck3 = nick_the_old }");
	mappers::NicknameMapper nicknameMapper;
	nicknameMapper.loadMappingRules(nicknameRules);
	EU5::CultureManager cultureManager;
	const mappers::TraitMapper traitMapper;
	EU5::CharacterManager characterManager;
	characterManager.loadMappers(nicknameMapper, {});
	characterManager.importRulers(countries, cultureManager, traitMapper, {}, eu5Localizations, date("1326.1.1"), date("1326.1.1"));

	EXPECT_EQ("nick_the_great", findCharacter(characterManager.getCharacters(), "ck3_1")->getDetails().nicknameKey);
	EXPECT_EQ("the_old", findCharacter(characterManager.getCharacters(), "ck3_2")->getDetails().nicknameKey);
	EXPECT_EQ("ck3_nick_the_honest", findCharacter(characterManager.getCharacters(), "ck3_3")->getDetails().nicknameKey);
	EXPECT_EQ("ck3_nickname_4", findCharacter(characterManager.getCharacters(), "ck3_4")->getDetails().nicknameKey);
	EXPECT_TRUE(findCharacter(characterManager.getCharacters(), "ck3_5")->getDetails().nicknameKey.empty());

	const auto& localizations = characterManager.getLocalizations();
	EXPECT_THAT(localizations.at("ck3_nick_the_honest"),
		 testing::UnorderedElementsAre(testing::Pair("english", "the Honest"), testing::Pair("french", "le Franc")));
	EXPECT_THAT(localizations.at("ck3_nickname_4"), testing::ElementsAre(testing::Pair("english", "the Lord of Banamba")));
	EXPECT_FALSE(localizations.contains("the_old")); // EU5's own needs nothing from us.
}

TEST(EU5World_CharacterManagerTests, housesEU5HasBecomeItsDynastiesAndThePlayersKeepsItsCoat)
{
	// Five kings: a Habsburg (linked by house key), the player, of the Piasts' own house (linked by its dynasty's name), a Piast of a branch
	// founded in play, a Bobson nobody knows, and a Fujiwara of the dynasty's own house, renamed Hok-ke in play.
	std::stringstream input;
	for (const auto id: {1, 2, 3, 4, 5})
		input << id << "={ first_name=\"King\" }\n";
	CK3::CharacterManager ck3Characters;
	ck3Characters.loadCharacters(input);

	std::stringstream dynastyInput("key=699");
	const auto piastDynasty = std::make_shared<CK3::Dynasty>(dynastyInput, 1590);
	std::stringstream fujiwaraDynastyInput("key=japanese_fujiwara");
	const auto fujiwaraDynasty = std::make_shared<CK3::Dynasty>(fujiwaraDynastyInput, 5455);
	fujiwaraDynasty->setNameKey("dynn_Fujiwara");
	std::stringstream habsburgInput("key=house_habsburg");
	std::stringstream piastInput("name=\"dynn_Piast\" dynasty=1590");
	std::stringstream unijowInput("localized_name=\"Piast-Unijow\" dynasty=1590 parent_dynasty_house=1590");
	std::stringstream bobsonsInput("localized_name=\"Bobsons\"");
	const auto habsburg = std::make_shared<CK3::House>(habsburgInput, 10);
	const auto piast = std::make_shared<CK3::House>(piastInput, 1590);
	const auto unijow = std::make_shared<CK3::House>(unijowInput, 33571000);
	const auto bobsons = std::make_shared<CK3::House>(bobsonsInput, 20);
	std::stringstream hokkeInput("localized_name=\"Hok-ke\" dynasty=5455");
	const auto hokke = std::make_shared<CK3::House>(hokkeInput, 5455);
	hokke->setDynasty(fujiwaraDynasty);
	std::stringstream coatInput("pattern=\"pattern_solid.dds\"");
	piast->setCoat(std::make_shared<CK3::CoatOfArms>(coatInput, 5, commonItems::Color::Factory()));
	for (const auto& house: {piast, unijow})
		house->setDynasty(piastDynasty);
	for (const auto& house: {habsburg, piast, unijow, bobsons, hokke})
		house->setLocalizedNames({{"english", "Them"}});
	ck3Characters.getCharacter(1)->setHouse(habsburg);
	ck3Characters.getCharacter(2)->setHouse(piast);
	ck3Characters.getCharacter(3)->setHouse(unijow);
	ck3Characters.getCharacter(4)->setHouse(bobsons);
	ck3Characters.getCharacter(5)->setHouse(hokke);
	std::map<std::string, std::shared_ptr<EU5::Country>> countries;
	for (const auto& [tag, id]: std::vector<std::pair<std::string, long long>>{{"HAB", 1}, {"POL", 2}, {"UNI", 3}, {"BOB", 4}, {"FUJ", 5}})
		countries.emplace(tag, makeRealm(tag, ck3Characters.getCharacter(id)));

	std::stringstream dynastyRules(
		 "link = { eu5 = habsburg_dynasty ck3 = house_habsburg }\nlink = { eu5 = piast_dynasty ck3 = dynn_Piast }\nlink = { eu5 = fujiwara_dynasty ck3 = "
		 "dynn_Fujiwara }");
	mappers::DynastyMapper dynastyMapper;
	dynastyMapper.loadMappingRules(dynastyRules);
	EU5::CultureManager cultureManager;
	const mappers::TraitMapper traitMapper;
	EU5::CharacterManager characterManager;
	characterManager.loadMappers({}, dynastyMapper, 1590);
	characterManager.importRulers(countries, cultureManager, traitMapper, {}, {}, date("1326.1.1"), date("1326.1.1"));

	EXPECT_EQ("habsburg_dynasty", findCharacter(characterManager.getCharacters(), "ck3_1")->getDetails().dynasty);
	EXPECT_EQ("piast_dynasty", findCharacter(characterManager.getCharacters(), "ck3_2")->getDetails().dynasty);
	EXPECT_EQ("ck3_house_33571000", findCharacter(characterManager.getCharacters(), "ck3_3")->getDetails().dynasty);
	EXPECT_EQ("ck3_house_20", findCharacter(characterManager.getCharacters(), "ck3_4")->getDetails().dynasty);
	EXPECT_EQ("fujiwara_dynasty", findCharacter(characterManager.getCharacters(), "ck3_5")->getDetails().dynasty);

	// EU5 has the Habsburgs and the Piasts already; only the player's coat comes along for them.
	std::map<std::string, EU5::Dynasty> dynasties;
	for (const auto& dynasty: characterManager.getDynasties())
		dynasties.emplace(dynasty.key, dynasty);
	EXPECT_FALSE(dynasties.contains("habsburg_dynasty"));
	ASSERT_TRUE(dynasties.contains("piast_dynasty"));
	EXPECT_TRUE(dynasties.at("piast_dynasty").vanilla);
	ASSERT_TRUE(dynasties.at("piast_dynasty").sourceCoat);
	EXPECT_EQ("pattern_solid.dds", dynasties.at("piast_dynasty").sourceCoat->getPattern());
	EXPECT_FALSE(dynasties.at("ck3_house_33571000").vanilla);
	EXPECT_FALSE(characterManager.getLocalizations().contains("piast_dynasty"));
}
