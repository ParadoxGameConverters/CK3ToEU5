#ifndef OUT_CULTURES_H
#define OUT_CULTURES_H
#include "CultureManager/EU5CultureManager.h"
#include "VanillaSetupLoader/VanillaBlock.h"
#include <filesystem>
#include <map>
#include <ostream>
#include <vector>

/* The cultures CK3 made that EU5 never heard of. They go into a file of their own next to vanilla's.
 * Their dialects live inside the languages they belong to, so a language that gains one is written out whole again, vanilla's
 * dialects and all, with ours added.
 */

namespace OUT
{
void outCulture(std::ostream& output, const EU5::NewCulture& culture);
void exportCultures(const std::filesystem::path& outputName, const std::vector<EU5::NewCulture>& cultures);

void outDialect(std::ostream& output, const EU5::NewDialect& dialect);
void outLanguage(std::ostream& output, const std::string& language, const EU5::VanillaBlock& definition, const std::vector<EU5::NewDialect>& dialects);
void exportLanguages(const std::filesystem::path& outputName,
	 const std::map<std::string, EU5::VanillaBlock>& languageDefinitions,
	 const std::vector<EU5::NewDialect>& dialects);
} // namespace OUT

#endif // OUT_CULTURES_H
