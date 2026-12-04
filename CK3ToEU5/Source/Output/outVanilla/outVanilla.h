#ifndef OUT_VANILLA_H
#define OUT_VANILLA_H
#include "VanillaSetupLoader/VanillaSetupLoader.h"
#include <filesystem>
#include <map>
#include <ostream>

/* Setup files where nothing of CK3's goes, only what vanilla had outside CK3's map: art (minus vanished artists), wars, opinions,
 * rivalries, AI area preferences and personalities.
 */

namespace OUT
{
// 25_area_preferences.txt and 26_ai_personalities.txt: countries = { countries = { TAG = { ... } } }
void outVanillaCountryBlocks(std::ostream& output, const std::map<std::string, EU5::VanillaBlock>& vanillaBlocks);

void exportVanillaSurvivors(const std::filesystem::path& outputName, const EU5::VanillaSetupLoader& vanillaSetup);
} // namespace OUT

#endif // OUT_VANILLA_H
