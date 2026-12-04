#include "CK3Religion.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

CK3::Religion::Religion(std::istream& theStream, const long long theID): ID(theID)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::Religion::registerKeys()
{
	registerKeyword("tag", [this](std::istream& theStream) {
		tag = commonItems::getString(theStream);
	});
	registerKeyword("religion_type", [this](std::istream& theStream) {
		// Same thing as tag, without the quotes. Tag wins if both are there, and they always are.
		const auto religionType = commonItems::getString(theStream);
		if (tag.empty())
			tag = religionType;
	});
	registerKeyword("family", [this](std::istream& theStream) {
		family = commonItems::getString(theStream);
	});
	registerKeyword("faiths", [this](std::istream& theStream) {
		faithIDs = commonItems::getLlongs(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
