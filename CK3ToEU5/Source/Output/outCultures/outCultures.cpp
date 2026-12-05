#include "outCultures.h"
#include "CommonFunctions.h"
#include "Log.h"
#include "outFile.h"
#include <algorithm>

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
	if (!culture.cultureGroups.empty()) // EU5's own albanian has none
	{
		output << "\tculture_groups = {\n";
		for (const auto& group: culture.cultureGroups)
			output << "\t\t" << group << "\n";
		output << "\t}\n";
	}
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

void OUT::outReligion(std::ostream& output, const EU5::NewReligion& religion)
{
	output << religion.key << " = {\n";
	if (religion.color)
		output << "\tcolor " << religion.color->outputRgb() << "\n";
	output << "\tgroup = " << religion.group << "\n";
	if (!religion.language.empty())
		output << "\tlanguage = " << religion.language << "\n";
	if (!religion.tags.empty())
	{
		output << "\ttags = {";
		for (const auto& tag: religion.tags)
			output << " " << tag;
		output << " }\n";
	}
	output << "}\n";
}

void OUT::exportReligions(const std::filesystem::path& outputName,
	 const std::vector<EU5::NewReligion>& religions,
	 const std::map<std::filesystem::path, std::filesystem::path>& iconsToCopy)
{
	auto output = openOutputFile(outputName, "in_game/common/religions/ck3toeu5_religions.txt");
	output << commonItems::utf8BOM;
	for (const auto& religion: religions)
		outReligion(output, religion);
	output.close();

	for (const auto& [target, source]: iconsToCopy)
	{
		const auto& destination = "output" / outputName / target;
		std::error_code error;
		std::filesystem::create_directories(destination.parent_path(), error);
		if (!std::filesystem::copy_file(source, destination, std::filesystem::copy_options::overwrite_existing, error))
			Log(LogLevel::Warning) << "Could not copy " << source.string() << ": " << error.message();
	}
}

namespace
{
void outNames(std::ostream& output, const std::string& key, const std::vector<std::string>& names)
{
	output << "\t\t\t" << key << " = {";
	for (const auto& name: names)
	{
		if (name.find_first_of(" \t'") != std::string::npos)
			output << " \"" << name << "\"";
		else
			output << " " << name;
	}
	output << " }\n";
}
} // namespace

void OUT::outDialect(std::ostream& output, const EU5::NewDialect& dialect)
{
	output << "\t\t" << dialect.key << " = {\n";
	outNames(output, "male_names", dialect.maleNames);
	outNames(output, "female_names", dialect.femaleNames);
	output << "\t\t}\n";
}

void OUT::outLanguage(std::ostream& output, const std::string& language, const EU5::VanillaBlock& definition, const std::vector<EU5::NewDialect>& dialects)
{
	output << language << " = {\n";
	auto dialectsWritten = dialects.empty(); // Without new dialects, vanilla's block as it is.
	for (const auto& [key, raw]: definition.getItems())
	{
		if (key != "dialects" || dialectsWritten)
		{
			output << "\t" << key << " " << raw << "\n";
			continue;
		}
		// Vanilla's dialects, then ours, inside the one block.
		const auto closing = raw.find_last_of('}');
		output << "\t" << key << " " << (closing == std::string::npos ? raw : raw.substr(0, closing)) << "\n";
		for (const auto& dialect: dialects)
			outDialect(output, dialect);
		output << "\t}\n";
		dialectsWritten = true;
	}
	if (!dialectsWritten)
	{
		// The language stands in for itself among its dialects, as greek_language does, or EU5 no longer takes it by name: vanilla's
		// cultures that speak it would be left speechless.
		output << "\tdialects = {\n";
		output << "\t\t" << language << " = { default = yes }\n";
		for (const auto& dialect: dialects)
			outDialect(output, dialect);
		output << "\t}\n";
	}
	output << "}\n";
}

void OUT::exportLanguages(const std::filesystem::path& outputName,
	 const std::map<std::string, EU5::VanillaBlock>& languageDefinitions,
	 const std::map<std::string, std::vector<std::string>>& languageFiles,
	 const std::vector<EU5::NewDialect>& dialects)
{
	std::map<std::string, std::vector<EU5::NewDialect>> dialectsByLanguage;
	for (const auto& dialect: dialects)
		dialectsByLanguage[dialect.language].emplace_back(dialect);

	for (const auto& [language, languageDialects]: dialectsByLanguage)
		if (!languageDefinitions.contains(language))
			Log(LogLevel::Warning) << "Language " << language << " is nowhere to be found, so its " << languageDialects.size() << " new dialects can't join it.";

	for (const auto& [file, languages]: languageFiles)
	{
		if (file.empty() || std::ranges::none_of(languages, [&dialectsByLanguage](const std::string& language) {
				 return dialectsByLanguage.contains(language);
			 }))
			continue;
		auto output = openOutputFile(outputName, std::filesystem::path("in_game/common/languages") / file);
		output << commonItems::utf8BOM;
		for (const auto& language: languages)
		{
			const auto& dialectsItr = dialectsByLanguage.find(language);
			outLanguage(output,
				 language,
				 languageDefinitions.at(language),
				 dialectsItr == dialectsByLanguage.end() ? std::vector<EU5::NewDialect>{} : dialectsItr->second);
		}
		output.close();
	}
}
