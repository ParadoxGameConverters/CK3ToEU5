#ifndef OUT_SETUP_H
#define OUT_SETUP_H
#include "Date.h"
#include <filesystem>
#include <ostream>
#include <string>

/* Our bookmark and the plumbing of our setup folder. EU5 builds the start from every .txt in main_menu/setup/<folder>, as the
 * bookmark says; we bring our own folder and point our own bookmark at it. Files that only describe the map (roads, markets, institutions,
 * art...) simply include vanilla's, which is how Paradox's own test bookmark does it.
 *
 * Setup files carry no UTF-8 BOM. EU5 reads the setup folder as one stream, and a BOM in it is a stray token that wrecks the file
 * it starts (character_db, dynasty_manager and the rest all gone, and vanilla characters with them). Vanilla's have none either.
 * Everything under common/, setup/countries and localization does want one.
 */

namespace OUT
{
inline const std::string setupFolderName = "ck3toeu5";

void outBookmark(std::ostream& output, const date& startDate);
void outScenarios(std::ostream& output, const std::string& playerTag);
void outIncludeFile(std::ostream& output, const std::string& fileStem);
void outEmptyFile(std::ostream& output, const std::string& fileStem);

void exportBookmark(const std::filesystem::path& outputName, const date& startDate, const std::string& playerTag);
// The setup files we take from vanilla unchanged, or leave empty because everything in them belonged to vanilla countries.
void exportPassThroughSetupFiles(const std::filesystem::path& outputName, bool vanillaDevelopment);
} // namespace OUT

#endif // OUT_SETUP_H
