#include "War.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include "WarSide.h"

CK3::War::War(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	casusBelliParser.clearRegisteredKeywords();
}

void CK3::War::registerKeys()
{
	registerKeyword("attacker", [this](std::istream& theStream) {
		attackers = WarSide(theStream).getParticipants();
	});
	registerKeyword("defender", [this](std::istream& theStream) {
		defenders = WarSide(theStream).getParticipants();
	});
	registerKeyword("start_date", [this](std::istream& theStream) {
		startDate = date(commonItems::getString(theStream));
	});
	registerKeyword("casus_belli", [this](std::istream& theStream) {
		casusBelliParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	casusBelliParser.registerKeyword("type", [this](std::istream& theStream) {
		casusBelli = commonItems::getString(theStream);
	});
	casusBelliParser.registerKeyword("targeted_titles", [this](std::istream& theStream) {
		targetedTitles = commonItems::getLlongs(theStream);
	});
	casusBelliParser.registerKeyword("attacker", [this](std::istream& theStream) {
		attacker = commonItems::getLlong(theStream);
	});
	casusBelliParser.registerKeyword("defender", [this](std::istream& theStream) {
		defender = commonItems::getLlong(theStream);
	});
	casusBelliParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
