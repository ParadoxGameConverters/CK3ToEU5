#ifndef OUT_CHARACTERS_H
#define OUT_CHARACTERS_H
#include "CharacterManager/EU5Character.h"
#include "VanillaSetupLoader/VanillaBlock.h"
#include <filesystem>
#include <memory>
#include <ostream>
#include <vector>

namespace OUT
{
void outCharacter(std::ostream& output, const EU5::Character& character);
// 05_characters.txt. Vanilla's survivors first, then ours, parents before children in both (EU5 crashes otherwise).
void outCharacters(std::ostream& output,
	 const std::vector<std::pair<std::string, EU5::VanillaBlock>>& vanillaCharacters,
	 const std::vector<std::shared_ptr<EU5::Character>>& characters);

// 04_dynasties.txt. Vanilla's dynasties stay, they're only names and homes, and ours come on top.
void outDynasties(std::ostream& output, const std::vector<EU5::Dynasty>& dynasties);

void exportCharacters(const std::filesystem::path& outputName,
	 const std::vector<std::pair<std::string, EU5::VanillaBlock>>& vanillaCharacters,
	 const std::vector<std::shared_ptr<EU5::Character>>& characters,
	 const std::vector<EU5::Dynasty>& dynasties);
} // namespace OUT

#endif // OUT_CHARACTERS_H
