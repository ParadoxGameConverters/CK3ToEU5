#include "LocationTemplateLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "Parser.h"
#include "ParserHelpers.h"
#include <fstream>

void EU5::LocationTemplateLoader::loadLocationTemplates(const commonItems::ModFilesystem& modFS)
{
	const auto& file = modFS.GetActualFileLocation("in_game/map_data/location_templates.txt");
	if (!file)
	{
		Log(LogLevel::Warning) << "There is no in_game/map_data/location_templates.txt. Buildings may land where EU5 won't have them.";
		return;
	}
	std::ifstream templatesStream(*file);
	if (!templatesStream.is_open())
	{
		Log(LogLevel::Warning) << "Could not open " << file->string() << ". Buildings may land where EU5 won't have them.";
		return;
	}
	loadLocationTemplates(templatesStream);
	Log(LogLevel::Info) << "<> " << traits.size() << " locations know their lay of the land.";
}

void EU5::LocationTemplateLoader::loadLocationTemplates(std::istream& theStream)
{
	std::map<std::string, std::string> locationTraits;
	commonItems::parser templateParser;
	for (const std::string trait: {"topography", "vegetation", "climate", "raw_material"})
		templateParser.registerKeyword(trait, [&locationTraits, trait](std::istream& stream) {
			locationTraits[trait] = commonItems::getString(stream);
		});
	templateParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	commonItems::parser locationsParser;
	locationsParser.registerRegex(commonItems::catchallRegex, [this, &locationTraits, &templateParser](const std::string& location, std::istream& stream) {
		locationTraits.clear();
		templateParser.parseStream(stream);
		traits[location] = locationTraits;
	});
	locationsParser.parseStream(theStream);
}

std::optional<std::map<std::string, std::string>> EU5::LocationTemplateLoader::getTraits(const std::string& location) const
{
	if (const auto& traitsItr = traits.find(location); traitsItr != traits.end())
		return traitsItr->second;
	return std::nullopt;
}
