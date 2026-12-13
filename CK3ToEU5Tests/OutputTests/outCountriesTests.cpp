#include "CommonFunctions.h"
#include "outCountries/outCountries.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>

TEST(Output_CountriesTests, convertedCountryIsWrittenWithGovernmentAndTemplates)
{
	EU5::Country country("FRA");
	country.setLocations({"paris", "orleans"});
	country.setDeJureCores({"rouen", "caen"}); // Normandy, the English king's.
	auto& details = country.getDetails();
	details.capital = "paris";
	details.rank = "rank_kingdom";
	details.includes = {"catholic_monarchy"};
	details.governmentType = "monarchy";
	details.heirSelection = "salic_law";
	details.ruler = "ck3_1234";
	details.reignStart = date("1328.4.1");
	details.reforms = {"french_feudal_nobility"};
	details.laws = {{"medieval_levy_law", "noble_levies"}};
	details.acceptedCultures = {"picard"};
	details.courtLanguage = "french_language";

	std::stringstream output;
	OUT::outCountrySetup(output, country);

	std::stringstream expected;
	expected << "\t\tFRA = {\n";
	expected << "\t\t\town_control_core = { orleans paris }\n";
	expected << "\t\t\tour_cores_conquered_by_others = { caen rouen }\n";
	expected << "\t\t\tcapital = paris\n";
	expected << "\t\t\tcountry_rank = rank_kingdom\n";
	expected << "\t\t\tinclude = \"catholic_monarchy\"\n";
	expected << "\t\t\tstarting_technology_level = 3\n";
	expected << "\t\t\tgovernment = {\n";
	expected << "\t\t\t\ttype = monarchy\n";
	expected << "\t\t\t\their_selection = salic_law\n";
	expected << "\t\t\t\truler = ck3_1234\n";
	expected << "\t\t\t\truler_term = { character = ck3_1234 start_date = 1328.4.1 }\n";
	expected << "\t\t\t\treforms = {\n";
	expected << "\t\t\t\t\tfrench_feudal_nobility\n";
	expected << "\t\t\t\t}\n";
	expected << "\t\t\t\tlaws = {\n";
	expected << "\t\t\t\t\tmedieval_levy_law = noble_levies\n";
	expected << "\t\t\t\t}\n";
	expected << "\t\t\t}\n";
	expected << "\t\t\taccepted_cultures = { picard }\n";
	expected << "\t\t\tcourt_language = french_language\n";
	expected << "\t\t}\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_CountriesTests, discoveryIsWrittenAfterTheTemplates)
{
	EU5::Country country("FRA");
	country.setLocations({"paris"});
	auto& details = country.getDetails();
	details.includes = {"catholic_monarchy"};
	details.discovery.templates = {"expl_western_europe"};
	details.discovery.lists = {{"discovered_regions", {"france_region", "italy_region"}}, {"discovered_areas", {"north_sea_area"}}};

	std::stringstream output;
	OUT::outCountrySetup(output, country);

	EXPECT_THAT(output.str(),
		 testing::HasSubstr("\t\t\tinclude = \"catholic_monarchy\"\n"
								  "\t\t\tinclude = \"expl_western_europe\"\n"
								  "\t\t\tdiscovered_areas = { north_sea_area }\n"
								  "\t\t\tdiscovered_regions = { france_region italy_region }\n"));
}

TEST(Output_CountriesTests, vanillaCountryIsWrittenAsItWasMinusWhatCK3Took)
{
	std::stringstream input;
	input << "own_control_core = { stockholm norrtalje }\n";
	input << "include = \"catholic_monarchy\"\n";
	input << "capital = stockholm\n";
	EU5::VanillaCountry vanillaCountry(input);
	vanillaCountry.removeLocations({"stockholm"});
	EU5::Country country("SWE");
	country.setVanillaCountry(vanillaCountry);

	std::stringstream output;
	OUT::outCountrySetup(output, country);

	std::stringstream expected;
	expected << "\t\tSWE = {\n";
	expected << "\t\t\town_control_core = { norrtalje }\n";
	expected << "\t\t\tinclude = \"catholic_monarchy\"\n";
	expected << "\t\t\tcapital = norrtalje\n";
	expected << "\t\t}\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_CountriesTests, landlessConvertedCountriesStayOffTheMap)
{
	std::map<std::string, std::shared_ptr<EU5::Country>> countries;
	countries.emplace("FRA", std::make_shared<EU5::Country>("FRA"));
	countries.at("FRA")->setLocations({"paris"});
	countries.emplace("C00", std::make_shared<EU5::Country>("C00")); // a titular kingdom

	std::stringstream output;
	OUT::outCountriesSetup(output, countries, "age_3_discovery");

	EXPECT_THAT(output.str(), testing::HasSubstr("\t\tFRA = {\n"));
	EXPECT_THAT(output.str(), testing::Not(testing::HasSubstr("C00")));
	EXPECT_THAT(output.str(), testing::HasSubstr("current_age = age_3_discovery\n"));
}

TEST(Output_CountriesTests, definitionReplacesVanillasWithOurColorCultureAndReligion)
{
	EU5::Country country("FRA");
	auto& details = country.getDetails();
	details.color = commonItems::Color(std::array{10, 20, 30});
	details.culture = "norse_culture";
	details.religion = "tengri";

	std::stringstream output;
	OUT::outCountryDefinition(output, country);

	std::stringstream expected;
	expected << "REPLACE_OR_CREATE:FRA = {\n";
	expected << "\tcolor = rgb { 10 20 30 }\n";
	expected << "\tculture_definition = norse_culture\n";
	expected << "\treligion_definition = tengri\n";
	expected << "}\n";
	EXPECT_EQ(expected.str(), output.str());
}

TEST(Output_CountriesTests, aCountryGoneFromTheMapIsHistoric)
{
	std::stringstream input("color = rgb { 1 2 3 } color2 = rgb { 4 5 6 } culture_definition = latin_culture religion_definition = catholic");
	const EU5::CountrySetup definition(input, commonItems::Color::Factory());

	std::stringstream output;
	OUT::outHistoricDefinition(output, "LAT", definition);

	EXPECT_EQ(
		 "REPLACE_OR_CREATE:LAT = {\n\tcolor = rgb { 1 2 3 }\n\tcolor2 = rgb { 4 5 6 }\n\tculture_definition = latin_culture\n\treligion_definition = "
		 "catholic\n\tis_historic = yes\n}\n",
		 output.str());
}

TEST(Output_CountriesTests, countriesGoneFromTheMapAreStillSetUpWithTheirGovernment)
{
	std::map<std::string, std::shared_ptr<EU5::Country>> countries;
	countries.emplace("FRA", std::make_shared<EU5::Country>("FRA"));
	countries.at("FRA")->setLocations({"paris"});
	std::stringstream papInput;
	papInput << "own_control_core = { rome } capital = rome government = { type = theocracy ruler = pap_benedict }";
	EU5::VanillaCountry pope(papInput);
	pope.makeAbsent();
	std::stringstream fraInput;
	fraInput << "own_control_core = { paris }";
	const EU5::VanillaCountry vanillaFrance(fraInput);

	std::stringstream output;
	OUT::outCountriesSetup(output, countries, "age_1_traditions", {{"PAP", pope}, {"FRA", vanillaFrance}});

	EXPECT_THAT(output.str(), testing::HasSubstr("\t\tPAP = {\n\t\t\tgovernment = {\n\ttype = theocracy\n\truler = random\n}\n\t\t}\n"));
	EXPECT_THAT(output.str(), testing::Not(testing::HasSubstr("rome")));
	EXPECT_EQ(output.str().find("FRA = {"), output.str().rfind("FRA = {")); // FRA once: ours, not the absent one too
}

TEST(Output_CountriesTests, aReligiousSchoolIsWrittenWhenThereIsOne)
{
	EU5::Country country("GRA");
	country.setLocations({"granada"});
	country.getDetails().religiousSchool = "maliki_school";

	std::stringstream output;
	OUT::outCountrySetup(output, country);

	EXPECT_THAT(output.str(), testing::HasSubstr("religious_school = maliki_school"));
}

TEST(Output_CountriesTests, centralizationGoesIntoTheGovernmentAndTheTreasuryAfterIt)
{
	EU5::Country country("VEN");
	country.setLocations({"venice"});
	auto& details = country.getDetails();
	details.includes = {"catholic_republic"};
	details.centralization = 20;
	details.laws = {{"marriage_law", "monogamous_marriage"}};
	details.gold = 500;

	std::stringstream output;
	OUT::outCountrySetup(output, country);

	EXPECT_THAT(output.str(),
		 testing::HasSubstr("\t\t\tgovernment = {\n"
								  "\t\t\t\tcentralization_vs_decentralization = 20\n"
								  "\t\t\t\tlaws = {\n"
								  "\t\t\t\t\tmarriage_law = monogamous_marriage\n"
								  "\t\t\t\t}\n"
								  "\t\t\t}\n"
								  "\t\t\tcurrency_data = { gold = 500 }\n"
								  "\t\t}\n"));
}

TEST(Output_CountriesTests, noOpinionOnCentralizationOrTreasuryWritesNeither)
{
	EU5::Country country("VEN");
	country.setLocations({"venice"});

	std::stringstream output;
	OUT::outCountrySetup(output, country);

	EXPECT_THAT(output.str(), testing::Not(testing::HasSubstr("centralization_vs_decentralization")));
	EXPECT_THAT(output.str(), testing::Not(testing::HasSubstr("currency_data")));
}

TEST(Output_CountriesTests, theRulersRegnalNumberAndThoseOfTheirPredecessorsAreWritten)
{
	EU5::Country country("SWE");
	country.setLocations({"stockholm"});
	auto& details = country.getDetails();
	details.governmentType = "monarchy";
	details.ruler = "ck3_7";
	details.reignStart = date("1319.7.8");
	details.regnalNumber = 4;
	details.regnalNumbers = {{"name_magnus", 4}, {"name_eric", 11}};

	std::stringstream output;
	OUT::outCountrySetup(output, country);

	EXPECT_THAT(output.str(),
		 testing::HasSubstr("\t\t\t\truler_term = { character = ck3_7 start_date = 1319.7.8 regnal_number = 4 }\n"
								  "\t\t\t\tregnal_numbers = {\n"
								  "\t\t\t\t\tname_eric = 11\n"
								  "\t\t\t\t\tname_magnus = 4\n"
								  "\t\t\t\t}\n"));
}

TEST(Output_CountriesTests, pastRulersAreWrittenBeforeTheCurrentOne)
{
	EU5::Country country("SWE");
	country.setLocations({"stockholm"});
	auto& details = country.getDetails();
	details.governmentType = "monarchy";
	details.ruler = "ck3_7";
	details.reignStart = date("1319.7.8");
	details.regnalNumber = 4;
	details.pastRulerTerms = {{"ck3_5", date("1275.7.22"), date("1290.12.18"), 3}, {"ck3_6", date("1290.12.18"), date("1319.1.1"), std::nullopt}};

	std::stringstream output;
	OUT::outCountrySetup(output, country);

	EXPECT_THAT(output.str(),
		 testing::HasSubstr("\t\t\t\truler_term = { character = ck3_5 start_date = 1275.7.22 end_date = 1290.12.18 regnal_number = 3 }\n"
								  "\t\t\t\truler_term = { character = ck3_6 start_date = 1290.12.18 end_date = 1319.1.1 }\n"
								  "\t\t\t\truler_term = { character = ck3_7 start_date = 1319.7.8 regnal_number = 4 }\n"));
}

TEST(Output_CountriesTests, theNameAPopeTookIsWrittenWithEveryTerm)
{
	EU5::Country country("PAP");
	country.setLocations({"roma"});
	auto& details = country.getDetails();
	details.governmentType = "theocracy";
	details.ruler = "ck3_9";
	details.reignStart = date("1334.12.20");
	details.regnalNumber = 12;
	details.regnalName = "name_benedict";
	details.pastRulerTerms = {{"ck3_8", date("1316.8.7"), date("1334.12.4"), 22, "name_john"}};

	std::stringstream output;
	OUT::outCountrySetup(output, country);

	EXPECT_THAT(output.str(),
		 testing::HasSubstr("\t\t\t\truler_term = { character = ck3_8 start_date = 1316.8.7 end_date = 1334.12.4 regnal_number = 22 regnal_name = name_john }\n"
								  "\t\t\t\truler_term = { character = ck3_9 start_date = 1334.12.20 regnal_number = 12 regnal_name = name_benedict }\n"));
}
