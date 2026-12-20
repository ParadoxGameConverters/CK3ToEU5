#include "CK3Culture.h"
#include "CK3Text.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

namespace
{
constexpr long long noneID = 4294967295;
}

CK3::Culture::Culture(std::istream& theStream, const long long theID, const commonItems::Color::Factory& colorFactory): ID(theID)
{
	registerKeys(colorFactory);
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::Culture::registerKeys(const commonItems::Color::Factory& colorFactory)
{
	registerKeyword("culture_template", [this](std::istream& theStream) {
		cultureTemplate = commonItems::getString(theStream);
	});
	registerKeyword("name", [this](std::istream& theStream) {
		name = cleanUpText(commonItems::getString(theStream));
	});
	registerKeyword("heritage", [this](std::istream& theStream) {
		heritage = commonItems::getString(theStream);
	});
	registerKeyword("language", [this](std::istream& theStream) {
		language = commonItems::getString(theStream);
	});
	registerKeyword("ethos", [this](std::istream& theStream) {
		ethos = commonItems::getString(theStream);
	});
	registerKeyword("martial_custom", [this](std::istream& theStream) {
		martialCustom = commonItems::getString(theStream);
	});
	registerKeyword("traditions", [this](std::istream& theStream) {
		traditions = commonItems::getStrings(theStream);
	});
	registerKeyword("name_list", [this](std::istream& theStream) {
		auto nameList = commonItems::getString(theStream);
		if (nameList.starts_with("name_list_"))
			nameList = nameList.substr(10); // drop "name_list_", leave "polish"
		if (!nameList.empty())
			nameLists.emplace(nameList);
	});
	registerKeyword("parents", [this](std::istream& theStream) {
		parentIDs = commonItems::getLlongs(theStream);
	});
	registerKeyword("created", [this](std::istream& theStream) {
		creationDate = date(commonItems::getString(theStream));
	});
	registerKeyword("head", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			headID = theID;
	});
	registerKeyword("color", [this, &colorFactory](std::istream& theStream) {
		try
		{
			color = colorFactory.getColor(theStream);
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << "Culture " << ID << " has a broken color (" << e.what() << "). Leaving it colorless.";
		}
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
