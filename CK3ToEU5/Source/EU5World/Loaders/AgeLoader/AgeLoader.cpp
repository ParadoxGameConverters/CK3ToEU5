#include "AgeLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void EU5::AgeLoader::loadAges(const commonItems::ModFilesystem& modFS)
{
	registerKeys();
	for (const auto& file: modFS.GetAllFilesInFolder("in_game/common/age"))
	{
		if (file.extension() != ".txt")
			continue;
		parseFile(file);
	}
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << ages.size() << " ages loaded.";
}

void EU5::AgeLoader::loadAges(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::AgeLoader::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& ageName, std::istream& theStream) {
		std::optional<int> year;
		parser ageParser;
		ageParser.registerKeyword("year", [&year](std::istream& yearStream) {
			const auto yearString = commonItems::getString(yearStream);
			try
			{
				year = std::stoi(yearString);
			}
			catch (const std::exception&)
			{
				Log(LogLevel::Warning) << "Age year " << yearString << " is not a number.";
			}
		});
		ageParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
		ageParser.parseStream(theStream);
		if (!year)
		{
			Log(LogLevel::Warning) << "Age " << ageName << " has no year it starts in. Ignoring it.";
			return;
		}
		ages[ageName] = *year;
	});
}

std::string EU5::AgeLoader::getAgeForDate(const date& theDate) const
{
	// The latest age that has begun by then.
	std::string toReturn;
	int bestYear = 0;
	for (const auto& [ageName, year]: ages)
		if (year <= theDate.getYear() && (toReturn.empty() || year > bestYear))
		{
			toReturn = ageName;
			bestYear = year;
		}

	if (toReturn.empty())
	{
		Log(LogLevel::Warning) << "No age has begun by " << theDate << ". Starting in age_1_traditions, as vanilla does.";
		return "age_1_traditions";
	}
	return toReturn;
}
