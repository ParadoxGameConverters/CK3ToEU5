#include "CK3Variable.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

CK3::Variable::Variable(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	dataParser.clearRegisteredKeywords();
}

void CK3::Variable::registerKeys()
{
	registerKeyword("flag", [this](std::istream& theStream) {
		flag = commonItems::getString(theStream);
	});
	registerKeyword("data", [this](std::istream& theStream) {
		dataParser.parseStream(theStream);
	});
	registerKeyword("name", [this](std::istream& theStream) {
		name = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	dataParser.registerKeyword("type", [this](std::istream& theStream) {
		type = commonItems::getString(theStream);
	});
	dataParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
