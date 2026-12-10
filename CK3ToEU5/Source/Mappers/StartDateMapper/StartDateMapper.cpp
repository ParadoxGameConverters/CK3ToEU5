#include "StartDateMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <set>

void mappers::StartDateMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing manual start date.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	validateDate();
	Log(LogLevel::Info) << "<> Manual start date is " << startDate << ".";
}

void mappers::StartDateMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	validateDate();
}

void mappers::StartDateMapper::registerKeys()
{
	registerKeyword("year", [this](std::istream& theStream) {
		year = commonItems::getInt(theStream);
	});
	registerKeyword("month", [this](std::istream& theStream) {
		month = commonItems::getInt(theStream);
	});
	registerKeyword("day", [this](std::istream& theStream) {
		day = commonItems::getInt(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void mappers::StartDateMapper::validateDate()
{
	// No leap years in PDX games.
	const std::set twentyEightMonths = {2};
	const std::set thirtyMonths = {4, 6, 9, 11};

	if (month < 1 || month > 12 || day < 1 || day > 31 || (twentyEightMonths.contains(month) && day > 28) || (thirtyMonths.contains(month) && day > 30))
	{
		fallbackToDefault();
		return;
	}

	const date candidate(year, month, day);
	if (candidate < EU5_START_DATE || candidate > EU5_END_DATE)
	{
		fallbackToDefault();
		return;
	}

	startDate = candidate;
}

void mappers::StartDateMapper::fallbackToDefault()
{
	Log(LogLevel::Error) << "Invalid start date set in start_date.txt: " << year << "/" << month << "/" << day << " - falling back to " << EU5_START_DATE << ".";
	startDate = EU5_START_DATE;
}

date mappers::StartDateMapper::startOnSaveDate(const date& saveDate)
{
	if (saveDate > EU5_END_DATE)
	{
		Log(LogLevel::Warning) << "The save's date, " << saveDate << ", is past EU5's end date. Starting on " << EU5_START_DATE << " instead.";
		return EU5_START_DATE;
	}
	return saveDate;
}
