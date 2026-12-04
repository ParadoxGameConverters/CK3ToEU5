#include "CountyDetail.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

namespace
{
constexpr long long noneID = 4294967295;
}

CK3::CountyDetail::CountyDetail(std::istream& theStream, std::string theName): name(std::move(theName))
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::CountyDetail::registerKeys()
{
	registerKeyword("prosperity", [this](std::istream& theStream) {
		prosperity = commonItems::getInt(theStream);
	});
	registerKeyword("county_control", [this](std::istream& theStream) {
		countyControl = commonItems::getDouble(theStream);
	});
	registerKeyword("culture", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			cultureID = theID;
	});
	registerKeyword("rite", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			riteID = theID;
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
