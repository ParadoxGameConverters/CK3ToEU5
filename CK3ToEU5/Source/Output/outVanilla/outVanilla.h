#ifndef OUT_VANILLA_H
#define OUT_VANILLA_H
#include "ArtManager/ArtManager.h"
#include "DiplomacyManager/EU5Agreement.h"
#include "VanillaSetupLoader/VanillaSetupLoader.h"
#include <filesystem>
#include <map>
#include <ostream>

/* Setup files that keep what vanilla had outside CK3's map: art (minus vanished artists), opinions, rivalries, AI area preferences
 * and personalities. Opinions, rivalries and art get CK3's rulers' too.
 */

namespace OUT
{
// 25_area_preferences.txt and 26_ai_personalities.txt: countries = { countries = { TAG = { ... } } }
void outVanillaCountryBlocks(std::ostream& output, const std::map<std::string, EU5::VanillaBlock>& vanillaBlocks);

void outOpinion(std::ostream& output, const EU5::Opinion& opinion);
void outRivalry(std::ostream& output, const EU5::Rivalry& rivalry);
void outWorkOfArt(std::ostream& output, const EU5::WorkOfArt& work);

void exportVanillaSurvivors(const std::filesystem::path& outputName,
	 const EU5::VanillaSetupLoader& vanillaSetup,
	 const std::vector<EU5::Opinion>& opinions,
	 const std::vector<EU5::Rivalry>& rivalries,
	 const std::vector<EU5::WorkOfArt>& worksOfArt);
} // namespace OUT

#endif // OUT_VANILLA_H
