#include "CultureGroupParser.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

EU5::CultureGroupParser::CultureGroupParser(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::CultureGroupParser::registerKeys()
{
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
