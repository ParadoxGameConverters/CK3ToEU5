#ifndef OUT_CULTURES_H
#define OUT_CULTURES_H
#include "CultureManager/EU5CultureManager.h"
#include <filesystem>
#include <ostream>
#include <vector>

/* The cultures CK3 made that EU5 never heard of. They go into a file of their own next to vanilla's. */

namespace OUT
{
void outCulture(std::ostream& output, const EU5::NewCulture& culture);
void exportCultures(const std::filesystem::path& outputName, const std::vector<EU5::NewCulture>& cultures);
} // namespace OUT

#endif // OUT_CULTURES_H
