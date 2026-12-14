#include "WarSide.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <algorithm>

CK3::WarSide::WarSide(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	participantParser.clearRegisteredKeywords();
}

void CK3::WarSide::registerKeys()
{
	registerKeyword("participants", [this](std::istream& theStream) {
		for (const auto& blob: commonItems::blobList(theStream).getBlobs())
		{
			std::stringstream blobStream(blob);
			participantParser.parseStream(blobStream);
		}
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	participantParser.registerKeyword("character", [this](std::istream& theStream) {
		const auto characterID = commonItems::getLlong(theStream);
		if (std::ranges::find(participants, characterID) == participants.end())
			participants.emplace_back(characterID);
	});
	participantParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
