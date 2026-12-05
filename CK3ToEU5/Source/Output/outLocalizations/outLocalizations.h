#ifndef OUT_LOCALIZATIONS_H
#define OUT_LOCALIZATIONS_H
#include <filesystem>
#include <map>
#include <ostream>
#include <string>

/* Everything we name goes into one file per EU5 language, in replace/, so that our France's name beats vanilla's France's.
 * A language CK3 didn't give us falls back to English, and EU5 would show the raw key otherwise.
 */

namespace OUT
{
using Localizations = std::map<std::string, std::map<std::string, std::string>>; // key -> language -> text

void outLocalizations(std::ostream& output, const std::string& language, const Localizations& localizations);
void exportLocalizations(const std::filesystem::path& outputName, const Localizations& localizations);
} // namespace OUT

#endif // OUT_LOCALIZATIONS_H
