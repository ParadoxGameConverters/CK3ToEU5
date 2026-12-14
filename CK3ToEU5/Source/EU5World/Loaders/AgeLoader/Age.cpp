#include "Age.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

EU5::Age::Age(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::Age::registerKeys()
{
	registerKeyword("year", [this](std::istream& theStream) {
		const auto yearString = commonItems::getString(theStream);
		try
		{
			year = std::stoi(yearString);
		}
		catch (const std::exception&)
		{
			Log(LogLevel::Warning) << "Age year " << yearString << " is not a number.";
		}
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
