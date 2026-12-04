#include "Confederation.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

namespace
{
constexpr long long noneID = 4294967295;
}

CK3::Confederation::Confederation(std::istream& theStream, const long long theID, const commonItems::Color::Factory& colorFactory): ID(theID)
{
	registerKeys(colorFactory);
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::Confederation::registerKeys(const commonItems::Color::Factory& colorFactory)
{
	registerKeyword("type", [this](std::istream& theStream) {
		type = commonItems::getString(theStream);
	});
	registerKeyword("name", [this](std::istream& theStream) {
		name = commonItems::getString(theStream);
	});
	registerKeyword("color", [this, &colorFactory](std::istream& theStream) {
		try
		{
			color = colorFactory.getColor(theStream);
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << "Confederation " << ID << " has a color we can't read: " << e.what();
		}
	});
	registerKeyword("coat_of_arms", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			coatID = theID;
	});
	registerKeyword("leader", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			leaderID = theID;
	});
	registerKeyword("members", [this](std::istream& theStream) {
		memberIDs = commonItems::getLlongs(theStream);
	});
	registerKeyword("houses", [this](std::istream& theStream) {
		houseIDs = commonItems::getLlongs(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
