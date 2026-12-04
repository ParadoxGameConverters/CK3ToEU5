#include "outCultures.h"
#include "CommonFunctions.h"
#include "outFile.h"

void OUT::outCulture(std::ostream& output, const EU5::NewCulture& culture)
{
	output << culture.key << " = {\n";
	output << "\tlanguage = " << culture.language << "\n";
	if (culture.color)
		output << "\tcolor " << culture.color->outputRgb() << "\n";
	if (!culture.tags.empty())
	{
		output << "\ttags = {";
		for (const auto& tag: culture.tags)
			output << " " << tag;
		output << " }\n";
	}
	output << "\tculture_groups = {\n";
	for (const auto& group: culture.cultureGroups)
		output << "\t\t" << group << "\n";
	output << "\t}\n";
	output << "}\n";
}

void OUT::exportCultures(const std::filesystem::path& outputName, const std::vector<EU5::NewCulture>& cultures)
{
	auto output = openOutputFile(outputName, "in_game/common/cultures/ck3toeu5_cultures.txt");
	output << commonItems::utf8BOM;
	for (const auto& culture: cultures)
		outCulture(output, culture);
	output.close();
}
