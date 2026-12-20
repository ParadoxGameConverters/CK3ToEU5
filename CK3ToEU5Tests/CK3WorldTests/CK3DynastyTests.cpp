#include "CK3LocalizationLoader/CK3LocalizationLoader.h"
#include "CoatOfArmsManager/CK3CoatOfArmsManager.h"
#include "DynastyManager/CK3DynastyManager.h"
#include "DynastyManager/CK3House.h"
#include "HouseNameLoader/HouseNameLoader.h"
#include "gtest/gtest.h"

namespace
{
// Anonymised from an 1178 save: houses named by key, by name key with prefix, and by typed name.
std::stringstream dynastyInput()
{
	std::stringstream input;
	input << "dynasty_house={\n";
	input << "\t0={ name=\"dynn_Orsini\" found_date=600.1.1 head_of_house=57471 dynasty=0 historical={ 5442 5857 } motto={ key=\"motto_x_me\" } }\n";
	input << "\t1={ name=\"dynn_Villeneuve\" prefix=\"dynnp_de\" found_date=9999.1.1 dynasty=1 motto=\"\" }\n";
	input << "\t2={ key=\"house_hauteville\" dynasty=1 coat_of_arms_id=5 }\n";
	input << "\t3={ localized_name=\"Bobsons\" dynasty=55 }\n";
	input << "\t4={ name=\"dynn_Unknown_Folk\" }\n";
	input << "\t5=none\n";
	input << "}\n";
	input << "dynasties={\n";
	input << "\t0={ key=2 prestige={ currency=292.5 accumulated=1227 } coat_of_arms_id=1809 dynasty_head=57471 }\n";
	input << "\t1={ key=3 coat_of_arms_id=4294967295 }\n";
	input << "}\n";
	return input;
}
} // namespace

TEST(CK3World_DynastyTests, dynastiesAndHousesCanBeLoaded)
{
	auto input = dynastyInput();
	CK3::DynastyManager manager;
	manager.loadDynasties(input);

	EXPECT_EQ(2, manager.getDynasties().size());
	EXPECT_EQ(5, manager.getHouses().size());

	const auto& dynasty = manager.getDynasty(0);
	ASSERT_TRUE(dynasty);
	EXPECT_EQ("2", dynasty->getKey());
	EXPECT_EQ(1809, dynasty->getCoatID());
	EXPECT_EQ(57471, dynasty->getHeadID());
	EXPECT_FALSE(manager.getDynasty(1)->getCoatID());

	const auto& orsini = manager.getHouse(0);
	ASSERT_TRUE(orsini);
	EXPECT_EQ("dynn_Orsini", orsini->getNameKey());
	EXPECT_EQ(0, orsini->getDynastyID());
	EXPECT_EQ(57471, orsini->getHeadID());
	EXPECT_EQ("dynnp_de", manager.getHouse(1)->getPrefixKey());
	EXPECT_EQ("house_hauteville", manager.getHouse(2)->getKey());
	EXPECT_EQ("Bobsons", manager.getHouse(3)->getTypedName());
	EXPECT_FALSE(manager.getHouse(5));
}

TEST(CK3World_DynastyTests, housesAreLinkedToDynastiesAndCoats)
{
	auto input = dynastyInput();
	CK3::DynastyManager manager;
	manager.loadDynasties(input);
	std::stringstream coatInput;
	coatInput << "coat_of_arms_manager_database={ 5={ pattern=\"pattern_solid.dds\" } 1809={ pattern=\"pattern_checkers.dds\" } }\n";
	CK3::CoatOfArmsManager coatManager;
	coatManager.loadCoats(coatInput, commonItems::Color::Factory());

	manager.linkDynasties();
	manager.linkCoats(coatManager);

	ASSERT_TRUE(manager.getHouse(2)->getDynasty());
	EXPECT_EQ(1, manager.getHouse(2)->getDynasty()->getID());
	EXPECT_FALSE(manager.getHouse(3)->getDynasty()); // dynasty 55 doesn't exist, warned.
	ASSERT_TRUE(manager.getHouse(2)->getCoat());
	EXPECT_EQ("pattern_solid.dds", manager.getHouse(2)->getCoat()->getPattern());
	ASSERT_TRUE(manager.getDynasty(0)->getCoat());
	EXPECT_EQ("pattern_checkers.dds", manager.getDynasty(0)->getCoat()->getPattern());
}

TEST(CK3World_DynastyTests, aHouseShowsItsOwnCoatElseItsDynastys)
{
	auto input = dynastyInput();
	CK3::DynastyManager manager;
	manager.loadDynasties(input);
	std::stringstream coatInput;
	coatInput << "coat_of_arms_manager_database={ 5={ pattern=\"pattern_solid.dds\" } 1809={ pattern=\"pattern_checkers.dds\" } }\n";
	CK3::CoatOfArmsManager coatManager;
	coatManager.loadCoats(coatInput, commonItems::Color::Factory());

	manager.linkDynasties();
	manager.linkCoats(coatManager);

	ASSERT_TRUE(manager.getHouse(2)->getShownCoat()); // its own
	EXPECT_EQ("pattern_solid.dds", manager.getHouse(2)->getShownCoat()->getPattern());
	ASSERT_TRUE(manager.getHouse(0)->getShownCoat()); // Orsini have none of their own, their dynasty has.
	EXPECT_EQ("pattern_checkers.dds", manager.getHouse(0)->getShownCoat()->getPattern());
	EXPECT_FALSE(manager.getHouse(3)->getShownCoat()); // neither coat nor dynasty
}

TEST(CK3World_DynastyTests, houseNamesAreAlwaysLocalized)
{
	// A house is named by a localized key, by its definition in common/dynasty_houses, or by what the player typed. A key never
	// passes for a name.
	auto input = dynastyInput();
	CK3::DynastyManager manager;
	manager.loadDynasties(input);
	std::stringstream locInput;
	locInput << "l_english:\n dynn_Orsini:0 \"Orsini\"\n dynn_Villeneuve:0 \"Villeneuve\"\n dynn_Hauteville:0 \"Hauteville\"\n dynnp_de:0 \"de \"\n";
	std::stringstream frenchLocInput;
	frenchLocInput << "l_french:\n dynn_Villeneuve:0 \"Villeneuve\"\n dynnp_de:0 \"de \"\n";
	CK3::LocalizationLoader localizationLoader;
	localizationLoader.loadLocalizations(locInput);
	localizationLoader.loadLocalizations(frenchLocInput);
	std::stringstream houseNameInput;
	houseNameInput << "house_hauteville = { prefix = \"dynnp_de\" name = \"dynn_Hauteville\" dynasty = 1 }\n";
	CK3::HouseNameLoader houseNameLoader;
	houseNameLoader.loadHouseNames(houseNameInput);

	manager.localizeHouses(localizationLoader, houseNameLoader);

	EXPECT_EQ("Orsini", manager.getHouse(0)->getLocalizedName("english"));
	EXPECT_EQ("Orsini", manager.getHouse(0)->getLocalizedName("german")); // english fallback.
	EXPECT_EQ("de Villeneuve", manager.getHouse(1)->getLocalizedName("english"));
	EXPECT_EQ("de Villeneuve", manager.getHouse(1)->getLocalizedName("french"));
	EXPECT_EQ("de Hauteville", manager.getHouse(2)->getLocalizedName("english")); // key -> common/dynasty_houses -> localization.
	EXPECT_EQ("Bobsons", manager.getHouse(3)->getLocalizedName("english"));
	EXPECT_EQ("Unknown Folk", manager.getHouse(4)->getLocalizedName("english")); // nobody localized it; we tidy up the key.
}

TEST(CK3World_DynastyTests, aComposedHouseNameLosesItsLinks)
{
	// CK3 names a Japanese cadet house after the house it branched from, wrapped in links to it.
	std::stringstream input("localized_name=\"\x15ONCLICK:DYNASTY_HOUSE,5457 \x15TOOLTIP:DYNASTY_HOUSE,5457 \x15L; Takashina\x15!\x15!\x15!\" dynasty=5455");
	const CK3::House house(input, 67125239);

	EXPECT_EQ("Takashina", house.getTypedName());
}

TEST(CK3World_DynastyTests, onlyTheHouseADynastyStartedWithIsTheDynastysOwn)
{
	// From an 1326 save: the Piasts' own house, Silesia from common/dynasty_houses, and a branch founded in play.
	std::stringstream piastInput("name=\"dynn_Piast\" dynasty=1590");
	std::stringstream silesiaInput("key=house_piast_silesia dynasty=1590");
	std::stringstream unijowInput("localized_name=\"Piast-Unij\xC3\xB3w\" dynasty=1590 parent_dynasty_house=1590");
	const CK3::House piast(piastInput, 1590);
	const CK3::House silesia(silesiaInput, 12271);
	const CK3::House unijow(unijowInput, 33571000);

	EXPECT_TRUE(piast.isDynastysOwn());
	EXPECT_FALSE(silesia.isDynastysOwn());
	EXPECT_FALSE(unijow.isDynastysOwn());
	EXPECT_EQ(1590, unijow.getParentHouseID());
	EXPECT_FALSE(piast.getParentHouseID());
}

TEST(CK3World_DynastyTests, dynastiesTakeTheirNamesFromCommonDynasties)
{
	auto input = dynastyInput();
	CK3::DynastyManager manager;
	manager.loadDynasties(input);
	std::stringstream dynastyNameInput;
	dynastyNameInput << "2 = { name = \"dynn_Orsini\" culture = \"italian\" }\n";
	CK3::HouseNameLoader dynastyNameLoader;
	dynastyNameLoader.loadHouseNames(dynastyNameInput);

	manager.nameDynasties(dynastyNameLoader);

	EXPECT_EQ("dynn_Orsini", manager.getDynasty(0)->getNameKey()); // key 2
	EXPECT_TRUE(manager.getDynasty(1)->getNameKey().empty());		// key 3 has no definition here
}
