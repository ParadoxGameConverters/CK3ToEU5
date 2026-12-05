#include "outLocalizations.h"
#include "CommonFunctions.h"
#include "outFile.h"
#include <vector>

namespace
{
const std::vector<std::string>
	 eu5Languages{"english", "french", "german", "spanish", "russian", "polish", "braz_por", "japanese", "korean", "simp_chinese", "turkish"};

std::string escapeQuotes(const std::string& text)
{
	// A loc line is key: "text". Quotes inside would end it early.
	std::string toReturn;
	for (const auto character: text)
	{
		if (character == '"')
			toReturn += "\\\"";
		else if (character != '\n' && character != '\r')
			toReturn += character;
	}
	return toReturn;
}
} // namespace

void OUT::outLocalizations(std::ostream& output, const std::string& language, const Localizations& localizations)
{
	output << commonItems::utf8BOM << "l_" << language << ":\n";
	for (const auto& [key, texts]: localizations)
	{
		auto textItr = texts.find(language);
		if (textItr == texts.end())
			textItr = texts.find("english");
		if (textItr == texts.end())
			textItr = texts.begin();
		if (textItr == texts.end())
			continue;
		output << " " << key << ": \"" << escapeQuotes(textItr->second) << "\"\n";
	}
}

void OUT::exportLocalizations(const std::filesystem::path& outputName, const Localizations& localizations)
{
	for (const auto& language: eu5Languages)
	{
		auto output = openOutputFile(outputName, "main_menu/localization/" + language + "/replace/ck3toeu5_l_" + language + ".yml");
		outLocalizations(output, language, localizations);
		output.close();
	}
}
