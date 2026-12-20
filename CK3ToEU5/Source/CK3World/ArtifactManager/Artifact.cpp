#include "Artifact.h"
#include "CK3Text.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

CK3::Artifact::Artifact(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	historyParser.clearRegisteredKeywords();
	entryParser.clearRegisteredKeywords();
}

void CK3::Artifact::registerKeys()
{
	registerKeyword("name", [this](std::istream& theStream) {
		name = CK3::cleanUpText(commonItems::getString(theStream));
	});
	registerKeyword("description", [this](std::istream& theStream) {
		description = CK3::cleanUpText(commonItems::getString(theStream));
	});
	registerKeyword("type", [this](std::istream& theStream) {
		type = commonItems::getString(theStream);
	});
	registerKeyword("rarity", [this](std::istream& theStream) {
		rarity = commonItems::getString(theStream);
	});
	registerKeyword("owner", [this](std::istream& theStream) {
		ownerID = commonItems::getLlong(theStream);
	});
	registerKeyword("quality", [this](std::istream& theStream) {
		quality = commonItems::getInt(theStream);
	});
	registerKeyword("history", [this](std::istream& theStream) {
		historyParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	historyParser.registerKeyword("entries", [this](std::istream& theStream) {
		for (const auto& blob: commonItems::blobList(theStream).getBlobs())
		{
			std::stringstream blobStream(blob);
			entryParser.parseStream(blobStream);
		}
	});
	historyParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	entryParser.registerKeyword("date", [this](std::istream& theStream) {
		if (const date entryDate(commonItems::getString(theStream)); !creationDate || entryDate < *creationDate)
			creationDate = entryDate;
	});
	entryParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
