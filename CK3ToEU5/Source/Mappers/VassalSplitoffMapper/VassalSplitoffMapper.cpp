#include "VassalSplitoffMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void mappers::VassalSplitoffMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing vassal splitoff sensitivity.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> Vassal splitoff sensitivity is " << sensitivity << ".";
}

void mappers::VassalSplitoffMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::VassalSplitoffMapper::registerKeys()
{
	registerKeyword("sensitivity", [this](std::istream& theStream) {
		sensitivity = commonItems::getInt(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

double mappers::VassalSplitoffMapper::getFactor() const
{
	// 100 is neutral. Out of range values are ignored, same as CK3ToEU4.
	if (sensitivity > 1 && sensitivity < 1000)
		return 100.0 / static_cast<double>(sensitivity);
	return 1;
}
