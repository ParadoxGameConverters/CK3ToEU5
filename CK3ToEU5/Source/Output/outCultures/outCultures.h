#ifndef OUT_CULTURES_H
#define OUT_CULTURES_H
#include "CultureManager/EU5CultureManager.h"
#include "VanillaSetupLoader/VanillaBlock.h"
#include <filesystem>
#include <map>
#include <ostream>
#include <vector>

/* The cultures and religions CK3 made that EU5 never heard of. They go into files of their own next to vanilla's.
 * New dialects must sit inside their languages, and EU5 won't take a language twice (nor its dialects, with REPLACE_OR_CREATE), so
 * a vanilla languages file that gains a dialect is written out whole again under its own name, which replaces vanilla's.
 * A religion's icon is CK3's, or that of the EU5 religion it looks like.
 * Their dialects live inside the languages they belong to, so a language that gains one is written out whole again, vanilla's
 * dialects and all, with ours added.
 */

namespace OUT
{
void outCulture(std::ostream& output, const EU5::NewCulture& culture);
void exportCultures(const std::filesystem::path& outputName, const std::vector<EU5::NewCulture>& cultures);

void outReligion(std::ostream& output, const EU5::NewReligion& religion);
void exportReligions(const std::filesystem::path& outputName,
	 const std::vector<EU5::NewReligion>& religions,
	 const std::map<std::filesystem::path, std::filesystem::path>& iconsToCopy);

void outDialect(std::ostream& output, const EU5::NewDialect& dialect);
void outLanguage(std::ostream& output, const std::string& language, const EU5::VanillaBlock& definition, const std::vector<EU5::NewDialect>& dialects);
void exportLanguages(const std::filesystem::path& outputName,
	 const std::map<std::string, EU5::VanillaBlock>& languageDefinitions,
	 const std::map<std::string, std::vector<std::string>>& languageFiles,
	 const std::vector<EU5::NewDialect>& dialects);
} // namespace OUT

#endif // OUT_CULTURES_H
