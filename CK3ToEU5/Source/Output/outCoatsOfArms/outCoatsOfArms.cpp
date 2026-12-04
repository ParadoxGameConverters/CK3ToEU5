#include "outCoatsOfArms.h"
#include "CommonFunctions.h"
#include "Log.h"
#include "outFile.h"
#include <ranges>

void OUT::outCoatsOfArms(std::ostream& output, const std::map<std::string, std::shared_ptr<EU5::Country>>& countries)
{
	output << commonItems::utf8BOM;
	for (const auto& [tag, country]: countries)
	{
		if (!country->getDetails().coatOfArms)
			continue;
		output << tag << " = {\n";
		output << *country->getDetails().coatOfArms;
		output << "}\n";
	}
}

void OUT::exportCoatsOfArms(const std::filesystem::path& outputName,
	 const std::map<std::string, std::shared_ptr<EU5::Country>>& countries,
	 const std::map<std::filesystem::path, std::filesystem::path>& texturesToCopy)
{
	// zz_: loaded after vanilla's, so that our SWE's coat is the one that stays.
	auto output = openOutputFile(outputName, "main_menu/common/coat_of_arms/coat_of_arms/zz_ck3toeu5_coats_of_arms.txt");
	outCoatsOfArms(output, countries);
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
