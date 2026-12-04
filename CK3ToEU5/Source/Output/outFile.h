#ifndef OUT_FILE_H
#define OUT_FILE_H
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace OUT
{
// output/<outputName>/<relativePath>, folders and all. Throws if it can't, as nothing sensible comes of a half-written mod.
inline std::ofstream openOutputFile(const std::filesystem::path& outputName, const std::filesystem::path& relativePath)
{
	const auto& fullPath = "output" / outputName / relativePath;
	std::filesystem::create_directories(fullPath.parent_path());
	std::ofstream output(fullPath);
	if (!output.is_open())
		throw std::runtime_error("Could not create " + fullPath.string() + "! Is the output folder writable?");
	return output;
}
} // namespace OUT

#endif // OUT_FILE_H
