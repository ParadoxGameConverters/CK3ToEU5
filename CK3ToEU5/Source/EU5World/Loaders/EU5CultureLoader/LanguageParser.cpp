#include "LanguageParser.h"
#include "CommonRegexes.h"
#include "LanguageNames.h"
#include "Log.h"
#include "ParserHelpers.h"

EU5::LanguageParser::LanguageParser(std::istream& theStream, const commonItems::Color::Factory& colorFactory)
{
	registerKeys(colorFactory);
	parseStream(theStream);
	clearRegisteredKeywords();
	dialectsParser.clearRegisteredKeywords();
}

void EU5::LanguageParser::registerKeys(const commonItems::Color::Factory& colorFactory)
{
	registerKeyword("color", [this, &colorFactory](std::istream& theStream) {
		try
		{
			color = colorFactory.getColor(theStream);
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << "Language color is broken: " << e.what();
		}
	});
	registerKeyword("family", [this](std::istream& theStream) {
		family = commonItems::getString(theStream);
	});
	registerKeyword("male_names", [this](std::istream& theStream) {
		const auto names = LanguageNames(theStream).getNames();
		maleNames.insert(maleNames.end(), names.begin(), names.end());
	});
	registerKeyword("female_names", [this](std::istream& theStream) {
		const auto names = LanguageNames(theStream).getNames();
		femaleNames.insert(femaleNames.end(), names.begin(), names.end());
	});
	registerKeyword("dynasty_names", [this](std::istream& theStream) {
		const auto names = LanguageNames(theStream).getNames();
		dynastyNames.insert(dynastyNames.end(), names.begin(), names.end());
	});
	registerKeyword("lowborn", [this](std::istream& theStream) {
		const auto names = LanguageNames(theStream).getNames();
		lowbornNames.insert(lowbornNames.end(), names.begin(), names.end());
	});
	registerKeyword("default", [this](std::istream& theStream) {
		defaultDialect = commonItems::getString(theStream) == "yes";
	});
	registerKeyword("dialects", [this](std::istream& theStream) {
		dialectsParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	dialectsParser.registerRegex(commonItems::catchallRegex, [this, &colorFactory](const std::string& dialectName, std::istream& theStream) {
		// A bit of recursion is good for the soul.
		const auto dialect = std::make_shared<LanguageParser>(theStream, colorFactory);
		if (dialect->foundScalar())
		{
			Log(LogLevel::Warning) << "Dialect " << dialectName << " is not a block (" << *dialect->getScalar() << "). Ignoring.";
			return;
		}
		dialects[dialectName] = dialect;
	});
}
