#include "CharacterManager/CK3CharacterManager.h"
#include "CoatOfArmsManager/CK3CoatOfArmsManager.h"
#include "ConfederationManager/ConfederationManager.h"
#include "DynastyManager/CK3DynastyManager.h"
#include "VariableManager/CK3VariableManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
// Anonymised from an 1178 save: a house bloc and a league.
std::stringstream confederationInput()
{
	std::stringstream input;
	input << "database={\n";
	input << "\t0={\n";
	input << "\t\ttype=house_bloc_ceremony\t\t\tname=\"Matsudono Bloc\"\n";
	input << "\t\tcohesion=50\n";
	input << "\t\tleader=12293\n";
	input << "\t\thouses={ 12293 5455 999 }\n";
	input << "\t\tcolor=rgb { 163 61 60 }\n";
	input << "\t\tcoat_of_arms=4225\n";
	input << "\t\tstrong=4294967295\n";
	input << "\t}\n";
	input << "\t5={ type=lombard_league name=\"Lombard League\" members={ 56063 61764 998 } color=rgb { 54 167 156 } coat_of_arms=38248 strong=56063 }\n";
	input << "\t6=none\n";
	input << "}\n";
	return input;
}
} // namespace

TEST(CK3World_ConfederationTests, confederationsCanBeLoaded)
{
	auto input = confederationInput();
	CK3::ConfederationManager manager;
	manager.loadConfederations(input, commonItems::Color::Factory());

	EXPECT_EQ(2, manager.getConfederations().size());
	const auto& bloc = manager.getConfederation(0);
	ASSERT_TRUE(bloc);
	EXPECT_EQ("house_bloc_ceremony", bloc->getType());
	EXPECT_TRUE(bloc->isHouseBloc());
	EXPECT_EQ("Matsudono Bloc", bloc->getName());
	EXPECT_EQ(12293, bloc->getLeaderID());
	EXPECT_THAT(bloc->getHouseIDs(), testing::ElementsAre(12293, 5455, 999));
	EXPECT_EQ("= rgb { 163 61 60 }", bloc->getColor()->outputRgb());
	EXPECT_EQ(4225, bloc->getCoatID());

	const auto& league = manager.getConfederation(5);
	EXPECT_FALSE(league->isHouseBloc());
	EXPECT_THAT(league->getMemberIDs(), testing::ElementsAre(56063, 61764, 998));
	EXPECT_FALSE(manager.getConfederation(6));
}

TEST(CK3World_ConfederationTests, membersHousesAndCoatsAreLinked)
{
	auto input = confederationInput();
	CK3::ConfederationManager manager;
	manager.loadConfederations(input, commonItems::Color::Factory());

	std::stringstream characterInput;
	characterInput << "56063={ first_name=\"Guido\" } 61764={ first_name=\"Ugo\" }\n";
	CK3::CharacterManager characters;
	characters.loadCharacters(characterInput);
	std::stringstream houseInput;
	houseInput << "dynasty_house={ 12293={ name=\"dynn_Matsudono\" } 5455={ name=\"dynn_Kujo\" } }\n";
	CK3::DynastyManager dynasties;
	dynasties.loadDynasties(houseInput);
	std::stringstream coatInput;
	coatInput << "coat_of_arms_manager_database={ 4225={ pattern=\"pattern_solid.dds\" } }\n";
	CK3::CoatOfArmsManager coats;
	coats.loadCoats(coatInput, commonItems::Color::Factory());

	manager.linkCharacters(characters);
	manager.linkHouses(dynasties);
	manager.linkCoats(coats);

	const auto& bloc = manager.getConfederation(0);
	EXPECT_EQ(2, bloc->getHouses().size()); // house 999 doesn't exist, warned.
	ASSERT_TRUE(bloc->getLeaderHouse());
	EXPECT_EQ("dynn_Matsudono", bloc->getLeaderHouse()->getNameKey());
	ASSERT_TRUE(bloc->getCoat());

	const auto& league = manager.getConfederation(5);
	EXPECT_THAT(league->getMembers(), testing::ElementsAre(testing::Key(56063), testing::Key(61764)));
	EXPECT_FALSE(league->getCoat()); // coat 38248 doesn't exist, warned.
}

TEST(CK3World_VariableTests, variablesAndListsCanBeLoaded)
{
	std::stringstream input;
	input << "data={ {\n";
	input << "\t\tflag=temujin_was_born\n";
	input << "\t\tdata={ type=char identity=65552 }\n";
	input << "\t}\n";
	input << " {\n";
	input << "\t\tflag=seljuk_invasion_happened\n";
	input << "\t\tdata={ type=boolean identity=1 }\n";
	input << "\t}\n";
	input << "}\n";
	input << "list={ { name=\"pam_buried_saint_poi_list\" item={ type=prov identity=2575 } } }\n";
	CK3::VariableManager manager;
	manager.loadVariables(input);

	EXPECT_EQ(2, manager.getVariables().size());
	EXPECT_TRUE(manager.isSet("seljuk_invasion_happened"));
	EXPECT_EQ("boolean", manager.getVariables().at("seljuk_invasion_happened"));
	EXPECT_EQ("char", manager.getVariables().at("temujin_was_born"));
	EXPECT_FALSE(manager.isSet("flag_formed_kingdom_of_aragon"));
	EXPECT_THAT(manager.getLists(), testing::ElementsAre("pam_buried_saint_poi_list"));
}
