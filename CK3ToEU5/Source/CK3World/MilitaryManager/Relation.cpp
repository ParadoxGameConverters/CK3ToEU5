#include "Relation.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

CK3::Relation::Relation(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	truceParser.clearRegisteredKeywords();
}

void CK3::Relation::registerKeys()
{
	registerKeyword("first", [this](std::istream& theStream) {
		first = commonItems::getLlong(theStream);
	});
	registerKeyword("second", [this](std::istream& theStream) {
		second = commonItems::getLlong(theStream);
	});
	registerKeyword("alliances", [this](std::istream& theStream) {
		allied = !commonItems::blobList(theStream).getBlobs().empty();
	});
	registerRegex(R"(truce_\d+)", [this](const std::string& unused, std::istream& theStream) {
		truceParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	truceParser.registerKeyword("date", [this](std::istream& theStream) {
		if (const date end(commonItems::getString(theStream)); !truceEnd || end > *truceEnd)
			truceEnd = end;
	});
	truceParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
