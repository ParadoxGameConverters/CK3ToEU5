#include "Opinion.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

CK3::Opinion::Opinion(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	relationsParser.clearRegisteredKeywords();
}

void CK3::Opinion::registerKeys()
{
	registerKeyword("owner", [this](std::istream& theStream) {
		owner = commonItems::getLlong(theStream);
	});
	registerKeyword("target", [this](std::istream& theStream) {
		target = commonItems::getLlong(theStream);
	});
	registerKeyword("scripted_relations", [this](std::istream& theStream) {
		relationsParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	relationsParser.registerRegex(commonItems::catchallRegex, [this](const std::string& relation, std::istream& theStream) {
		relations.emplace(relation);
		commonItems::ignoreItem(relation, theStream);
	});
}
