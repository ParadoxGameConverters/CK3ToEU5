#include "outMetadataFile.h"
#include "Log.h"
#include <fstream>
#include <stdexcept>

void OUT::outMetadataFile(std::ostream& output, const std::filesystem::path& outputName, const std::string& targetVersion)
{
	// No replace_paths: we bring our own setup folder and point our own bookmark at it. The few vanilla files we must silence
	// (bookmarks, scenarios) we override by name.
	output << "{\n";
	output << "\t\"name\": \"Converted - " << outputName.string() << "\",\n";
	output << "\t\"id\": \"ck3toeu5." << outputName.string() << "\",\n";
	output << "\t\"version\": \"1\",\n";
	// version.txt says which EU5 we target (maxTarget = "1.4"); any of its patches will do.
	const auto supportedVersion = targetVersion.empty() ? std::string("*") : targetVersion + ".*";
	if (targetVersion.empty())
		Log(LogLevel::Warning) << "version.txt names no target EU5 version. The mod will claim to support any.";
	output << "\t\"supported_game_version\": \"" << supportedVersion << "\",\n";
	output << "\t\"short_description\": \"Conversion from CK3: " << outputName.string() << "\",\n";
	output << "\t\"tags\": [\"Alternative History\", \"Historical\"],\n";
	output << "\t\"picture\": \"thumbnail.png\",\n";
	output << "\t\"relationships\": [],\n";
	output << "\t\"game_custom_data\": {\n";
	output << "\t\t\"multiplayer_synchronized\": true\n";
	output << "\t}\n";
	output << "}\n";
}

void OUT::exportMetadataFile(const std::filesystem::path& outputName, const std::string& targetVersion)
{
	std::filesystem::create_directories("output" / outputName / ".metadata");
	std::ofstream output("output" / outputName / ".metadata/metadata.json");
	if (!output.is_open())
		throw std::runtime_error("Could not create " + outputName.string() + "/.metadata/metadata.json");
	outMetadataFile(output, outputName, targetVersion);
	output.close();
}
