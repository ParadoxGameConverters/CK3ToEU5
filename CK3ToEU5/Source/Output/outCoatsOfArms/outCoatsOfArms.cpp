#include "outCoatsOfArms.h"
#include "CommonFunctions.h"
#include "Log.h"
#include "outFile.h"
#include <ranges>

void OUT::outCoatsOfArms(std::ostream& output,
	 const std::map<std::string, std::shared_ptr<EU5::Country>>& countries,
	 const std::map<std::string, std::string>& dynastyCoats)
{
	for (const auto& [tag, country]: countries)
	{
		if (!country->getDetails().coatOfArms)
			continue;
		output << tag << " = {\n";
		output << *country->getDetails().coatOfArms;
		output << "}\n";
	}
	for (const auto& [dynasty, coat]: dynastyCoats)
	{
		output << dynasty << " = {\n";
		output << coat;
		output << "}\n";
	}
}

void OUT::exportCoatsOfArms(const std::filesystem::path& outputName,
	 const std::map<std::string, std::shared_ptr<EU5::Country>>& countries,
	 const std::map<std::string, std::string>& dynastyCoats,
	 const std::map<std::filesystem::path, std::filesystem::path>& texturesToCopy)
{
	// Only countries EU5 has no flag for get a coat here, and our own dynasties (see CoatOfArmsManager); zz_ keeps it loading after
	// vanilla all the same.
	auto output = openOutputFile(outputName, "main_menu/common/coat_of_arms/coat_of_arms/zz_ck3toeu5_coats_of_arms.txt");
	outCoatsOfArms(output, countries, dynastyCoats);
	output.close();

	for (const auto& [target, source]: texturesToCopy)
	{
		const auto& destination = "output" / outputName / target;
		std::error_code error;
		std::filesystem::create_directories(destination.parent_path(), error);
		if (!std::filesystem::copy_file(source, destination, std::filesystem::copy_options::overwrite_existing, error))
			Log(LogLevel::Warning) << "Could not copy " << source.string() << ": " << error.message();
	}
}
