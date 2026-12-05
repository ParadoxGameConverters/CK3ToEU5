#include "CommonFunctions.h"
#include "outDiplomacy/outDiplomacy.h"
#include "outLocalizations/outLocalizations.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Output_DiplomacyTests, agreementsFollowVanillasSurvivors)
{
	std::stringstream vanillaInput;
	vanillaInput << "first = AZT second = TLA";
	const std::vector<std::pair<std::string, EU5::VanillaBlock>> vanillaRelations{{"rival", EU5::VanillaBlock(vanillaInput)}};
	const std::vector<EU5::Agreement> agreements{{"dependency", "FRA", "BRI", "vassal", date("1300.1.1")}, {"dependency", "FRA", "NRM", "", std::nullopt}};

	std::stringstream output;
	OUT::outDiplomacy(output, vanillaRelations, agreements);

	std::stringstream expected;
	expected << "diplomacy_manager = {\n";
	expected << "\trival = {\n\tfirst = AZT\n\tsecond = TLA\n}\n";
	expected << "\tdependency = { first = FRA second = BRI subject_type = vassal start_date = 1300.1.1 }\n";
	expected << "\tdependency = { first = FRA second = NRM }\n";
	expected << "}\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_DiplomacyTests, organizationIsWrittenWithRolesLawsAndVariables)
{
	EU5::InternationalOrganization hre;
	hre.type = "hre";
	hre.creationDate = date("962.2.2");
	hre.members = {"BOH", "SAX"};
	hre.leader = "BOH";
	hre.locations = {"prague", "dresden"};
	hre.roles = {{"emperor", {"BOH"}}, {"elector", {"BOH", "SAX"}}};
	hre.laws = {"hre_religion_catholic"};
	hre.variables = {{"imperial_authority", "5"}};

	std::stringstream output;
	OUT::outInternationalOrganization(output, hre);

	std::stringstream expected;
	expected << "\tadd_international_organization = {\n";
	expected << "\t\ttype = hre\n";
	expected << "\t\tcreation_date = 962.2.2\n";
	expected << "\t\tmembers = { BOH SAX }\n";
	expected << "\t\tleader = BOH\n";
	expected << "\t\tlocations = { prague dresden }\n";
	expected << "\t\temperor = { BOH }\n";
	expected << "\t\telector = { BOH SAX }\n";
	expected << "\t\tlaws = { hre_religion_catholic }\n";
	expected << "\t\tvariables = {\n";
	expected << "\t\t\timperial_authority = 5\n";
	expected << "\t\t}\n";
	expected << "\t}\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_LocalizationsTests, missingLanguagesFallBackToEnglishAndQuotesAreEscaped)
{
	const OUT::Localizations localizations{{"FRA", {{"english", "France"}, {"french", "Royaume de \"France\""}}}, {"FRA_ADJ", {{"german", "Französisch"}}}};

	std::stringstream french;
	std::stringstream russian;
	OUT::outLocalizations(french, "french", localizations);
	OUT::outLocalizations(russian, "russian", localizations);

	EXPECT_EQ(std::string(commonItems::utf8BOM) + "l_french:\n FRA: \"Royaume de \\\"France\\\"\"\n FRA_ADJ: \"Französisch\"\n", french.str());
	EXPECT_EQ(std::string(commonItems::utf8BOM) + "l_russian:\n FRA: \"France\"\n FRA_ADJ: \"Französisch\"\n", russian.str());
}

TEST(Output_DiplomacyTests, armiesFollowVanillasSurvivors)
{
	std::stringstream vanillaInput;
	vanillaInput << "country = MOR location = taourirt";
	const std::vector<std::pair<std::string, EU5::VanillaBlock>> vanillaArmies{{"army", EU5::VanillaBlock(vanillaInput)}};
	const std::vector<EU5::Army> armies{{"FRA", "paris", "a_footmen", 2}};

	std::stringstream output;
	OUT::outArmies(output, vanillaArmies, armies);

	std::stringstream expected;
	expected << "unit_manager = {\n";
	expected << "\tarmy = {\n\tcountry = MOR\n\tlocation = taourirt\n}\n";
	expected << "\tarmy = {\n";
	expected << "\t\tcountry = FRA\n";
	expected << "\t\tlocation = paris\n";
	expected << "\t\tsub_units = {\n";
	expected << "\t\t\ta_footmen = { strength = 1 }\n";
	expected << "\t\t\ta_footmen = { strength = 1 }\n";
	expected << "\t\t}\n";
	expected << "\t}\n";
	expected << "}\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_DiplomacyTests, alliancesAreScriptedMutualRelations)
{
	std::stringstream output;
	OUT::outDiplomacy(output, {}, {{"scripted_mutual", "CAS", "NAV", "", std::nullopt, "alliance"}});

	EXPECT_EQ("diplomacy_manager = {\n\tscripted_mutual = { first = CAS second = NAV type = alliance }\n}\n", output.str());
}

TEST(Output_DiplomacyTests, ck3WarsAndTrucesFollowVanillasSurvivors)
{
	std::stringstream vanillaInput;
	vanillaInput << "attacker = TEU defender = POL months = 120";
	const std::vector<std::pair<std::string, EU5::VanillaBlock>> vanillaWars{{"truce", EU5::VanillaBlock(vanillaInput)}};
	EU5::War war;
	war.attackers = {{"CAS", "Instigator", "", ""}, {"NAV", "Scripted", "CAS", "alliance"}};
	war.defenders = {{"ARA", "Target", "", ""}};
	war.targetLocation = "valencia";
	war.startDate = date("1331.6.1");
	war.actionDate = date("1337.3.1");
	const std::vector<EU5::Truce> truces{{"ARA", "POR", date("1337.3.1"), 27}};

	std::stringstream output;
	OUT::outWars(output, vanillaWars, {war, war}, truces);

	std::stringstream expectedWar;
	expectedWar << "\t\ttake_province = { type = conquer_province casus_belli = cb_conquer_province location = valencia }\n";
	expectedWar << "\t\tstart_date = 1331.6.1\n";
	expectedWar << "\t\taction = 1337.3.1\n";
	expectedWar << "\t\tattacker = { country = CAS request = { reason = Instigator } }\n";
	expectedWar << "\t\tattacker = { country = NAV request = { caller = CAS reason = Scripted which = alliance } }\n";
	expectedWar << "\t\tdefender = { country = ARA request = { reason = Target } }\n";
	expectedWar << "\t}\n";
	std::stringstream expected;
	expected << "war_manager = {\n";
	expected << "\ttruce = {\n\tattacker = TEU\n\tdefender = POL\n\tmonths = 120\n}\n";
	expected << "\twar = {\n\t\twar_name = { name = \"NORMAL_WAR_NAME\" ordinal = 1 first = { name = \"CAS\" } second = { name = \"ARA\" } }\n";
	expected << expectedWar.str();
	expected << "\twar = {\n\t\twar_name = { name = \"NORMAL_WAR_NAME\" ordinal = 2 first = { name = \"CAS\" } second = { name = \"ARA\" } }\n";
	expected << expectedWar.str();
	expected << "\ttruce = { attacker = ARA defender = POR start_date = 1337.3.1 months = 27 }\n";
	expected << "}\n";
	EXPECT_EQ(expected.str(), output.str());
}
