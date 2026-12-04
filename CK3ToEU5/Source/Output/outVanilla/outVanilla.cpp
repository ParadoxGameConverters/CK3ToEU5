#include "outVanilla.h"
#include "CommonFunctions.h"
#include "outDiplomacy/outDiplomacy.h"
#include "outFile.h"
#include "outSetup/outSetup.h"

void OUT::outVanillaCountryBlocks(std::ostream& output, const std::map<std::string, EU5::VanillaBlock>& vanillaBlocks)
{
	output << commonItems::utf8BOM;
	output << "countries = {\n";
	output << "\tcountries = {\n";
	for (const auto& [tag, block]: vanillaBlocks)
		output << "\t\t" << block.toString(tag) << "\n";
	output << "\t}\n";
	output << "}\n";
}

void OUT::exportVanillaSurvivors(const std::filesystem::path& outputName, const EU5::VanillaSetupLoader& vanillaSetup)
{
	const auto setupPath = std::filesystem::path("main_menu/setup") / setupFolderName;

	auto art = openOutputFile(outputName, setupPath / "11_art.txt");
	outVanillaManager(art, "work_of_art_manager", vanillaSetup.getArt());
	art.close();

	auto wars = openOutputFile(outputName, setupPath / "16_wars.txt");
	outVanillaManager(wars, "war_manager", vanillaSetup.getWars());
	wars.close();

	auto opinions = openOutputFile(outputName, setupPath / "18_opinions.txt");
	outVanillaManager(opinions, "diplomacy_manager", vanillaSetup.getOpinions());
	opinions.close();

	auto rivals = openOutputFile(outputName, setupPath / "20_rivals.txt");
	outVanillaManager(rivals, "diplomacy_manager", vanillaSetup.getRivals());
	rivals.close();

	auto areaPreferences = openOutputFile(outputName, setupPath / "25_area_preferences.txt");
	outVanillaCountryBlocks(areaPreferences, vanillaSetup.getAreaPreferences());
	areaPreferences.close();

	auto aiPersonalities = openOutputFile(outputName, setupPath / "26_ai_personalities.txt");
	outVanillaCountryBlocks(aiPersonalities, vanillaSetup.getAIPersonalities());
	aiPersonalities.close();
}
