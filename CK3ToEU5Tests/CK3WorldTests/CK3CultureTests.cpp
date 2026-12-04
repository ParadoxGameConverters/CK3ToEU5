#include "CK3LocalizationLoader/CK3LocalizationLoader.h"
#include "CultureManager/CK3CultureManager.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

namespace
{
std::stringstream cultureManagerInput()
{
	// Anonymised from an 1178 save: a base culture, a hybrid of two, a divergence of one, and a broken parent.
	std::stringstream input;
	input << "cultures={\n";
	input << "\t0={\n";
	input << "\t\tculture_template=\"akan\"\n";
	input << "\t\tculture_era_data={ { type=culture_era_tribal progress=100 } }\n";
	input << "\t\tname=\"akan\"\n";
	input << "\t\tethos=ethos_communal\n";
	input << "\t\theritage=heritage_akan\n";
	input << "\t\tlanguage=language_akan\n";
	input << "\t\tmartial_custom=martial_custom_male_only\n";
	input << "\t\ttraditions={ tradition_hill_dwellers tradition_ancestor_worship }\n";
	input << "\t\tname_list=name_list_akan\n";
	input << "\t\tcolor=rgb { 120 80 40 }\n";
	input << "\t}\n";
	input << "\t1={ culture_template=\"french\" name=\"french\" heritage=heritage_frankish name_list=name_list_french }\n";
	input << "\t2={\n";
	input << "\t\tname=\"Afro-Frankish\"\n";
	input << "\t\tparents={ 0 1 }\n";
	input << "\t\tcreated=1150.3.4\n";
	input << "\t\thead=12345\n";
	input << "\t\theritage=heritage_frankish\n";
	input << "\t\tname_list=name_list_french name_list=name_list_akan\n";
	input << "\t}\n";
	input << "\t3={ name=\"Bobish\" parents={ 1 } }\n";
	input << "\t4={ name=\"Lost\" parents={ 77 } }\n";
	input << "\t5=none\n";
	input << "}\n";
	return input;
}
} // namespace

TEST(CK3World_CultureTests, cultureCanBeLoaded)
{
	auto input = cultureManagerInput();
	CK3::CultureManager manager;
	manager.loadCultures(input, commonItems::Color::Factory());

	EXPECT_EQ(5, manager.getCultures().size());
	const auto& akan = manager.getCulture(0);
	ASSERT_TRUE(akan);
	EXPECT_EQ("akan", akan->getTemplate());
	EXPECT_EQ("akan", akan->getName());
	EXPECT_EQ("heritage_akan", akan->getHeritage());
	EXPECT_EQ("language_akan", akan->getLanguage());
	EXPECT_EQ("ethos_communal", akan->getEthos());
	EXPECT_EQ("martial_custom_male_only", akan->getMartialCustom());
	EXPECT_THAT(akan->getTraditions(), testing::ElementsAre("tradition_hill_dwellers", "tradition_ancestor_worship"));
	EXPECT_THAT(akan->getNameLists(), testing::UnorderedElementsAre("akan"));
	EXPECT_EQ("= rgb { 120 80 40 }", akan->getColor()->outputRgb());
	EXPECT_FALSE(akan->isDynamic());
	EXPECT_FALSE(manager.getCulture(5));
}

TEST(CK3World_CultureTests, hybridsAndDivergencesAreRecognized)
{
	auto input = cultureManagerInput();
	CK3::CultureManager manager;
	manager.loadCultures(input, commonItems::Color::Factory());

	const auto& hybrid = manager.getCulture(2);
	EXPECT_TRUE(hybrid->isDynamic());
	EXPECT_TRUE(hybrid->isHybrid());
	EXPECT_FALSE(hybrid->isDivergent());
	EXPECT_EQ(date(1150, 3, 4), hybrid->getCreationDate());
	EXPECT_EQ(12345, hybrid->getHeadID());
	EXPECT_THAT(hybrid->getNameLists(), testing::UnorderedElementsAre("french", "akan"));

	const auto& divergence = manager.getCulture(3);
	EXPECT_TRUE(divergence->isDivergent());
	EXPECT_FALSE(divergence->isHybrid());
}

TEST(CK3World_CultureTests, parentsAreLinkedAndDanglingOnesSkipped)
{
	auto input = cultureManagerInput();
	CK3::CultureManager manager;
	manager.loadCultures(input, commonItems::Color::Factory());
	manager.linkParents();

	const auto& hybrid = manager.getCulture(2);
	ASSERT_EQ(2, hybrid->getParents().size());
	EXPECT_EQ("akan", hybrid->getParents()[0]->getName());
	EXPECT_EQ("french", hybrid->getParents()[1]->getName());
	EXPECT_TRUE(manager.getCulture(4)->getParents().empty()); // parent 77 doesn't exist, warned.
}

TEST(CK3World_CultureTests, culturesAreLocalized)
{
	auto input = cultureManagerInput();
	CK3::CultureManager manager;
	manager.loadCultures(input, commonItems::Color::Factory());
	std::stringstream locInput;
	locInput << "l_english:\n akan:0 \"Akan\"\n";
	std::stringstream frenchLocInput;
	frenchLocInput << "l_french:\n akan:0 \"Akan (fr)\"\n";
	CK3::LocalizationLoader localizationLoader;
	localizationLoader.loadLocalizations(locInput);
	localizationLoader.loadLocalizations(frenchLocInput);
	manager.localizeCultures(localizationLoader);

	// Base cultures by their template key, in every language.
	EXPECT_EQ("Akan", manager.getCulture(0)->getLocalizedNames().at("english"));
	EXPECT_EQ("Akan (fr)", manager.getCulture(0)->getLocalizedNames().at("french"));
	// Templates without localization fall back to their name.
	EXPECT_EQ("french", manager.getCulture(1)->getLocalizedNames().at("english"));
	// Dynamic ones are named already.
	EXPECT_EQ("Afro-Frankish", manager.getCulture(2)->getLocalizedNames().at("english"));
}
