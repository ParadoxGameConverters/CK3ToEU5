#include "EU5DynastyLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void EU5::DynastyLoader::loadDynasties(const commonItems::ModFilesystem& modFS)
{
	if (const auto& file = modFS.GetActualFileLocation("main_menu/setup/1337/04_dynasties.txt"))
	{
		registerKeys();
		parseFile(*file);
		clearRegisteredKeywords();
		dynastiesParser.clearRegisteredKeywords();
	}
	Log(LogLevel::Info) << "<> " << dynasties.size() << " EU5 dynasties loaded.";
}

void EU5::DynastyLoader::loadDynasties(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	dynastiesParser.clearRegisteredKeywords();
}

void EU5::DynastyLoader::registerKeys()
{
	registerKeyword("dynasty_manager", [this](std::istream& theStream) {
		dynastiesParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	dynastiesParser.registerRegex(commonItems::catchallRegex, [this](const std::string& dynasty, std::istream& theStream) {
		dynasties.insert(dynasty);
		commonItems::ignoreItem(dynasty, theStream);
	});
}
