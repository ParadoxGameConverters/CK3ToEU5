#include "CK3NamedColorLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void CK3::NamedColorLoader::loadNamedColors(const commonItems::ModFilesystem& modFS)
{
	registerKeys();
	for (const auto& file: modFS.GetAllFilesInFolder("common/named_colors"))
	{
		if (file.extension() != ".txt")
			continue;
		parseFile(file);
	}
	clearRegisteredKeywords();
	colorsParser.clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << colorFactory.getRegisteredColors().size() << " named colors loaded.";
}

void CK3::NamedColorLoader::loadNamedColors(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	colorsParser.clearRegisteredKeywords();
}

void CK3::NamedColorLoader::registerKeys()
{
	registerKeyword("colors", [this](std::istream& theStream) {
		colorsParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	colorsParser.registerRegex(commonItems::catchallRegex, [this](const std::string& colorName, std::istream& theStream) {
		try
		{
			colorFactory.addNamedColor(colorName, theStream);
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << "Named color " << colorName << " is broken (" << e.what() << "). Skipping.";
		}
	});
}
