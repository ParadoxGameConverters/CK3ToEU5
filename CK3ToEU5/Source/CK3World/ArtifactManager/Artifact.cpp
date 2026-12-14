#include "Artifact.h"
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
		name = cleanUpText(commonItems::getString(theStream));
	});
	registerKeyword("description", [this](std::istream& theStream) {
		description = cleanUpText(commonItems::getString(theStream));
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

std::string CK3::Artifact::cleanUpText(const std::string& text)
{
	// "A gift from \x15ONCLICK:CHARACTER,1 \x15TOOLTIP:CHARACTER,1 \x15L \x15high Adey\x15!\x15!\x15!" reads "A gift from Adey".
	// A \x15 opens a code that runs to the next space; \x15! closes one. What's between is what the player sees.
	std::string clean;
	for (size_t position = 0; position < text.size(); ++position)
	{
		if (text[position] == '\x15')
		{
			if (position + 1 < text.size() && text[position + 1] == '!')
				++position;
			else if (const auto space = text.find(' ', position); space != std::string::npos)
				position = space;
			else
				break;
			continue;
		}
		if (text[position] == '\\' && position + 1 < text.size() && text[position + 1] == '"')
			continue; // The save escapes quotes; the localization writer will do its own.
		clean += text[position];
	}
	return clean;
}
