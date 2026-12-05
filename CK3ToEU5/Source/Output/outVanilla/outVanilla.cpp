#include "outVanilla.h"
#include "CommonFunctions.h"
#include "outDiplomacy/outDiplomacy.h"
#include "outFile.h"
#include "outSetup/outSetup.h"

void OUT::outVanillaCountryBlocks(std::ostream& output, const std::map<std::string, EU5::VanillaBlock>& vanillaBlocks)
{
	output << "countries = {\n";
	output << "\tcountries = {\n";
	for (const auto& [tag, block]: vanillaBlocks)
		output << "\t\t" << block.toString(tag) << "\n";
	output << "\t}\n";
	output << "}\n";
}

void OUT::outOpinion(std::ostream& output, const EU5::Opinion& opinion)
{
	output << "\topinion = { first = " << opinion.first << " second = " << opinion.second << " type = " << opinion.type << " }\n";
}

void OUT::outWorkOfArt(std::ostream& output, const EU5::WorkOfArt& work)
{
	output << "\t" << work.type << " = { location = " << work.location << " origin = " << work.location << " quality = " << work.quality
			 << " creation_date = " << work.creationDate << " key = " << work.key << " }\n";
}

void OUT::outRivalry(std::ostream& output, const EU5::Rivalry& rivalry)
{
	output << "\trival = { first = " << rivalry.first << " second = " << rivalry.second << " }\n";
}

namespace
{
// diplomacy_manager = { <vanilla's> <ours> }
template <typename T>
void outDiplomacyManager(std::ostream& output,
	 const std::vector<std::pair<std::string, EU5::VanillaBlock>>& vanillaBlocks,
	 const std::vector<T>& ours,
	 void (*outOne)(std::ostream&, const T&))
{
	output << "diplomacy_manager = {\n";
	for (const auto& [key, block]: vanillaBlocks)
		output << "\t" << block.toString(key) << "\n";
	for (const auto& one: ours)
		outOne(output, one);
	output << "}\n";
}
} // namespace

void OUT::exportVanillaSurvivors(const std::filesystem::path& outputName,
	 const EU5::VanillaSetupLoader& vanillaSetup,
	 const std::vector<EU5::Opinion>& opinions,
	 const std::vector<EU5::Rivalry>& rivalries,
	 const std::vector<EU5::WorkOfArt>& worksOfArt)
{
	const auto setupPath = std::filesystem::path("main_menu/setup") / setupFolderName;

	auto art = openOutputFile(outputName, setupPath / "11_art.txt");
	art << "work_of_art_manager = {\n";
	for (const auto& [key, block]: vanillaSetup.getArt())
		art << "\t" << block.toString(key) << "\n";
	for (const auto& work: worksOfArt)
		outWorkOfArt(art, work);
	art << "}\n";
	art.close();

	auto opinionsOutput = openOutputFile(outputName, setupPath / "18_opinions.txt");
	outDiplomacyManager(opinionsOutput, vanillaSetup.getOpinions(), opinions, &outOpinion);
	opinionsOutput.close();

	auto rivalsOutput = openOutputFile(outputName, setupPath / "20_rivals.txt");
	outDiplomacyManager(rivalsOutput, vanillaSetup.getRivals(), rivalries, &outRivalry);
	rivalsOutput.close();

	auto areaPreferences = openOutputFile(outputName, setupPath / "25_area_preferences.txt");
	outVanillaCountryBlocks(areaPreferences, vanillaSetup.getAreaPreferences());
	areaPreferences.close();

	auto aiPersonalities = openOutputFile(outputName, setupPath / "26_ai_personalities.txt");
	outVanillaCountryBlocks(aiPersonalities, vanillaSetup.getAIPersonalities());
	aiPersonalities.close();
}
