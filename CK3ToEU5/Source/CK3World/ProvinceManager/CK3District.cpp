#include "CK3District.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

namespace
{
constexpr long long emptySlot = 4294967295;
}

CK3::District::District(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::District::registerKeys()
{
	registerKeyword("buildings", [this](std::istream& theStream) {
		for (const auto buildingID: commonItems::getLlongs(theStream))
			if (buildingID != emptySlot)
				buildingIDs.emplace_back(buildingID);
	});
	registerKeyword("type", [this](std::istream& theStream) {
		type = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
