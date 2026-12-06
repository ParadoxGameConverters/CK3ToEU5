#include "SetupTemplateLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void EU5::SetupTemplateLoader::loadSetupTemplates(const commonItems::ModFilesystem& modFS)
{
	registerKeys();
	for (const auto& file: modFS.GetAllFilesInFolder("main_menu/setup/templates"))
	{
		if (file.extension() != ".txt")
			continue;
		currentTemplate = SetupTemplate();
		parseFile(file);
		setupTemplates[file.stem().string()] = currentTemplate;
	}
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << setupTemplates.size() << " setup templates loaded.";
}

void EU5::SetupTemplateLoader::loadSetupTemplate(const std::string& name, std::istream& theStream)
{
	registerKeys();
	currentTemplate = SetupTemplate();
	parseStream(theStream);
	setupTemplates[name] = currentTemplate;
	clearRegisteredKeywords();
}

void EU5::SetupTemplateLoader::registerKeys()
{
	registerKeyword("government", [this](std::istream& theStream) {
		parser governmentParser;
		governmentParser.registerKeyword("centralization_vs_decentralization", [this](std::istream& valueStream) {
			const auto value = commonItems::getString(valueStream);
			try
			{
				currentTemplate.centralization = std::stoi(value);
			}
			catch (const std::exception&)
			{
				Log(LogLevel::Warning) << "A setup template's centralization_vs_decentralization of " << value << " is not a number.";
			}
		});
		governmentParser.registerKeyword("laws", [this](std::istream& lawsStream) {
			for (const auto& [law, policy]: commonItems::assignments(lawsStream).getAssignments())
				currentTemplate.laws[law] = policy;
		});
		governmentParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
		governmentParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<EU5::SetupTemplate> EU5::SetupTemplateLoader::getSetupTemplate(const std::string& name) const
{
	if (const auto& templateItr = setupTemplates.find(name); templateItr != setupTemplates.end())
		return templateItr->second;
	return std::nullopt;
}
