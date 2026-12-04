#include "outSetup.h"
#include "CommonFunctions.h"
#include "outFile.h"
#include <map>
#include <ranges>

namespace
{
// Whatever goes into a file nothing of vanilla's survives in. Each manager must still be there, empty.
const std::map<std::string, std::string> emptyManagers{{"04_religious_orders", "religious_order_manager = {\n}\n"},
	 {"16_wars", "war_manager = {\n}\n"},
	 {"18_opinions", "diplomacy_manager = {\n}\n"},
	 {"20_rivals", "diplomacy_manager = {\n}\n"},
	 {"25_area_preferences", "countries = {\n\tcountries = {\n\t}\n}\n"},
	 {"26_ai_personalities", "countries = {\n\tcountries = {\n\t}\n}\n"}};
} // namespace

void OUT::outBookmark(std::ostream& output, const date& startDate)
{
	// Our file has vanilla's name, so vanilla's bookmarks are gone. They'd start a world whose countries we've changed under them.
	output << commonItems::utf8BOM;
	output << "bookmark_" << setupFolderName << " = {\n";
	output << "\tstart_date = " << startDate << "\n";
	output << "\tend_date = 1836.12.31\n";
	output << "\tsetup_folder = \"setup/" << setupFolderName << "\"\n";
	output << "}\n";
}

void OUT::outScenarios(std::ostream& output, const std::string& playerTag)
{
	// Vanilla's scenarios want vanilla's France and Castile. The only scenario we can vouch for is the player's own.
	output << commonItems::utf8BOM;
	if (playerTag.empty())
		return;
	output << playerTag << "_scenario = {\n";
	output << "\tcountry = " << playerTag << "\n";
	output << "\tflag = " << playerTag << "\n";
	output << "\tplayer_playstyle = MILITARY\n";
	output << "\tplayer_proficiency = NOVICE\n";
	output << "\tbookmark = bookmark_" << setupFolderName << "\n";
	output << "}\n";
}

void OUT::outIncludeFile(std::ostream& output, const std::string& fileStem)
{
	output << "# Nothing of CK3 in here. Vanilla's, as it is.\n";
	output << "include = \"setup/1337/" << fileStem << "\"\n";
}

void OUT::outEmptyFile(std::ostream& output, const std::string& fileStem)
{
	output << "# Everything vanilla had in here belonged to countries that are no more.\n";
	if (const auto& managerItr = emptyManagers.find(fileStem); managerItr != emptyManagers.end())
		output << managerItr->second;
}

void OUT::exportBookmark(const std::filesystem::path& outputName, const date& startDate, const std::string& playerTag)
{
	auto bookmarks = openOutputFile(outputName, "main_menu/common/bookmarks/00_bookmarks.txt");
	outBookmark(bookmarks, startDate);
	bookmarks.close();

	auto scenarios = openOutputFile(outputName, "main_menu/common/scenarios/00_scenarios.txt");
	outScenarios(scenarios, playerTag);
	scenarios.close();
}

void OUT::exportPassThroughSetupFiles(const std::filesystem::path& outputName, const bool vanillaDevelopment)
{
	const auto setupPath = std::filesystem::path("main_menu/setup") / setupFolderName;
	for (const auto& fileStem:
		 {"02_core", "03_markets", "08_institutions", "09_roads", "11_art", "19_diseases", "21_locations", "22_situations", "24_town_rights"})
	{
		auto output = openOutputFile(outputName, setupPath / (std::string(fileStem) + ".txt"));
		outIncludeFile(output, fileStem);
		output.close();
	}
	if (vanillaDevelopment)
	{
		auto output = openOutputFile(outputName, setupPath / "14_development.txt");
		outIncludeFile(output, "14_development");
		output.close();
	}
	for (const auto& fileStem: emptyManagers | std::views::keys)
	{
		auto output = openOutputFile(outputName, setupPath / (fileStem + ".txt"));
		outEmptyFile(output, fileStem);
		output.close();
	}
}
