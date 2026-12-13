#include "CK3LocalizationLoader/CK3LocalizationLoader.h"
#include "CharacterManager/CK3CharacterManager.h"
#include "CoatOfArmsManager/CK3CoatOfArmsManager.h"
#include "CountyManager/CountyManager.h"
#include "LandedTitlesLoader/LandedTitlesLoader.h"
#include "ProvinceManager/CK3ProvinceManager.h"
#include "TitleManager/TitleManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(CK3World_TitleTests, titleCanBeLoadedFromSave)
{
	// e_hre from an 1178 save, trimmed.
	std::stringstream input;
	input << "type=title_type_default_static\tkey=e_hre\n";
	input << "variables={ data={ { flag=hre_elector_7 data={ type=lt identity=882 } } } }\n";
	input << "de_jure_vassals={ 3643 959 1161 }\n";
	input << "holder=56663\n";
	input << "date=1152.2.15\n";
	input << "heir={ 66088 59299 }\n";
	input << "claim={ 53762 56455 }\n";
	input << "history={ 800.12.25=10313 814.1.28={ type=destroyed holder=10313 } 1137.12.4={ type=election holder=51842 } 1152.2.15=56663 }\n";
	input << "capital=869\n";
	input << "laws={ male_only_law princely_elective_succession_law }\n";
	input << "succession_election={ electors={ 56663 58045 61546 } candidates={ 55603 } nominations={ { elector=56663 candidate=66088 } } }\n";
	input << "coat_of_arms_id=3\n";
	input << "history_government=feudal_government\n";
	input << "title_name_data={ name=\"Holy Roman Empire\" article=\"the \" adj=\"Imperial\" }\n";
	input << "confederation=4294967295\n";
	const CK3::Title title(input, 202, commonItems::Color::Factory());

	EXPECT_EQ(202, title.getID());
	EXPECT_EQ("e_hre", title.getName());
	EXPECT_EQ("title_type_default_static", title.getType());
	EXPECT_EQ(CK3::LEVEL::EMPIRE, title.getLevel());
	EXPECT_THAT(title.getDJVassalIDs(), testing::ElementsAre(3643, 959, 1161));
	EXPECT_EQ(56663, title.getHolderID());
	EXPECT_EQ(date(1152, 2, 15), title.getCreationDate());
	EXPECT_THAT(title.getHeirIDs(), testing::ElementsAre(66088, 59299));
	EXPECT_THAT(title.getClaimantIDs(), testing::ElementsAre(53762, 56455));
	EXPECT_THAT(title.getHolderHistoryIDs(),
		 testing::ElementsAre(testing::Pair(date(800, 12, 25), 10313),
			  testing::Pair(date(814, 1, 28), std::nullopt), // destroyed
			  testing::Pair(date(1137, 12, 4), 51842),
			  testing::Pair(date(1152, 2, 15), 56663)));
	EXPECT_EQ(869, title.getCapitalID());
	EXPECT_TRUE(title.getLaws().contains("princely_elective_succession_law"));
	EXPECT_THAT(title.getElectorIDs(), testing::ElementsAre(56663, 58045, 61546));
	EXPECT_EQ(3, title.getCoatID());
	EXPECT_EQ("feudal_government", title.getHistoryGovernment());
	EXPECT_EQ("Holy Roman Empire", title.getDisplayName());
	EXPECT_EQ("Imperial", title.getAdjective());
	EXPECT_EQ("the ", title.getArticle());
	EXPECT_FALSE(title.getConfederationID());
	EXPECT_FALSE(title.isRenamed());
}

TEST(CK3World_TitleTests, latestHistoricalNameIsTheAlteredName)
{
	std::stringstream input;
	input << "key=h_roman_empire holder=1\n";
	input << "title_name_data={ name=\"Roman Empire\" title_history_names={ { date=1.1.1 name=\"h_roman_empire\" } { date=1100.1.1 name=\"Second Rome\" } } }\n";
	const CK3::Title title(input, 0, commonItems::Color::Factory());

	EXPECT_EQ("Second Rome", title.getAlteredName());
	EXPECT_TRUE(title.isRenamed());

	std::stringstream input2;
	input2 << "key=h_roman_empire holder=1 title_name_data={ title_history_names={ { date=1.1.1 name=\"h_roman_empire\" } } }\n";
	const CK3::Title title2(input2, 0, commonItems::Color::Factory());
	EXPECT_FALSE(title2.getAlteredName()); // same as the key, nothing altered.
}

TEST(CK3World_TitleTests, holderlessTitlesHaveNoDeFactoLiege)
{
	std::stringstream input;
	input << "key=c_ghost de_facto_liege=5 de_jure_liege=6\n";
	const CK3::Title title(input, 0, commonItems::Color::Factory());

	EXPECT_FALSE(title.getDFLiegeID());
	EXPECT_EQ(6, title.getDJLiegeID());
}

TEST(CK3World_TitleTests, displayNameFormattingIsStripped)
{
	EXPECT_EQ("Plain", CK3::Title::cleanUpDisplayName("Plain"));
	// \x15L plus one formatting character opens a link whose text we keep; \x15! closes it.
	EXPECT_EQ("Kingdom of link Reborn", CK3::Title::cleanUpDisplayName("Kingdom of \x15Lxlink\x15! Reborn"));
}

TEST(CK3World_TitleTests, levelsComeFromPrefixesTemplatesOrHierarchy)
{
	std::stringstream input;
	// The insides of the save's landed_titles={ }.
	input << "dynamic_templates={ { key=\"x_d_mc_0\" tier=duchy dyn=yes } { key=\"d_laamp_1\" tier=kingdom } }\n";
	input << "\tlanded_titles={\n";
	input << "\t\t1={ key=b_one holder=1 }\n";
	input << "\t\t2={ key=x_d_mc_0 holder=1 }\n";
	input << "\t\t3={ key=x_x_custom holder=1 de_jure_vassals={ 4 } }\n";
	input << "\t\t4={ key=k_vassal holder=1 de_jure_liege=3 }\n";
	input << "\t\t5={ key=x_x_under holder=1 de_jure_liege=4 }\n";
	input << "\t\t6={ key=x_x_alone holder=1 }\n";
	input << "\t\t7={ key=d_laamp_1 holder=1 }\n";
	input << "\t\t8=none\n";
	input << "\t}\n";
	CK3::TitleManager manager;
	manager.loadTitles(input, commonItems::Color::Factory());
	manager.linkTitles();

	EXPECT_EQ(7, manager.getTitles().size());
	EXPECT_EQ(CK3::LEVEL::BARONY, manager.getTitle("b_one")->getLevel());
	EXPECT_EQ(CK3::LEVEL::DUCHY, manager.getTitle("x_d_mc_0")->getLevel());
	EXPECT_EQ(CK3::LEVEL::DUCHY, manager.getTitle("d_laamp_1")->getLevel());	// the prefix wins over the template, as in CK3ToEU4.
	EXPECT_EQ(CK3::LEVEL::EMPIRE, manager.getTitle("x_x_custom")->getLevel()); // one above its kingdom.
	EXPECT_EQ(CK3::LEVEL::DUCHY, manager.getTitle("x_x_under")->getLevel());	// one below its kingdom.
	EXPECT_EQ(CK3::LEVEL::EMPIRE, manager.getTitle("x_x_alone")->getLevel());	// no clue at all.
	EXPECT_TRUE(manager.getTitle("x_d_mc_0")->getLandedTitle() == nullptr);
	EXPECT_EQ(2, manager.getTitleByID(2)->getID());
	EXPECT_FALSE(manager.getTitleByID(8));
}
