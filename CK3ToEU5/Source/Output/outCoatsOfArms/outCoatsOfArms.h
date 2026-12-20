#ifndef OUT_COATS_OF_ARMS_H
#define OUT_COATS_OF_ARMS_H
#include "CountryManager/EU5Country.h"
#include <filesystem>
#include <map>
#include <memory>
#include <ostream>

/* Our countries' and dynasties' coats of arms, and the CK3 textures they need that EU5 lacks. */

namespace OUT
{
void outCoatsOfArms(std::ostream& output,
	 const std::map<std::string, std::shared_ptr<EU5::Country>>& countries,
	 const std::map<std::string, std::string>& dynastyCoats);
void exportCoatsOfArms(const std::filesystem::path& outputName,
	 const std::map<std::string, std::shared_ptr<EU5::Country>>& countries,
	 const std::map<std::string, std::string>& dynastyCoats,
	 const std::map<std::filesystem::path, std::filesystem::path>& texturesToCopy);
} // namespace OUT

#endif // OUT_COATS_OF_ARMS_H
