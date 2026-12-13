#include "NicknameMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::NicknameMapping::NicknameMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::NicknameMapping::registerKeys()
{
	registerKeyword("eu5", [this](std::istream& theStream) {
		eu5Nickname = commonItems::getString(theStream);
	});
	registerKeyword("ck3", [this](std::istream& theStream) {
		ck3Nicknames.insert(commonItems::getString(theStream));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
