#ifndef OUT_METADATA_FILE_H
#define OUT_METADATA_FILE_H
#include <filesystem>
#include <ostream>
#include <string>

namespace OUT
{
void outMetadataFile(std::ostream& output, const std::filesystem::path& outputName, const std::string& targetVersion);
void exportMetadataFile(const std::filesystem::path& outputName, const std::string& targetVersion);
} // namespace OUT

#endif // OUT_METADATA_FILE_H
