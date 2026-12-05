#include "ArtifactManager.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

std::string CK3::ArtifactManager::cleanUpText(const std::string& text)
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

void CK3::ArtifactManager::loadArtifacts(std::istream& theStream)
{
	Artifact artifact;

	commonItems::parser entryParser;
	entryParser.registerKeyword("date", [&artifact](std::istream& stream) {
		if (const date entryDate(commonItems::getString(stream)); !artifact.creationDate || entryDate < *artifact.creationDate)
			artifact.creationDate = entryDate;
	});
	entryParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	commonItems::parser historyParser;
	historyParser.registerKeyword("entries", [&entryParser](std::istream& stream) {
		for (const auto& blob: commonItems::blobList(stream).getBlobs())
		{
			std::stringstream blobStream(blob);
			entryParser.parseStream(blobStream);
		}
	});
	historyParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	commonItems::parser artifactParser;
	artifactParser.registerKeyword("name", [&artifact](std::istream& stream) {
		artifact.name = cleanUpText(commonItems::getString(stream));
	});
	artifactParser.registerKeyword("description", [&artifact](std::istream& stream) {
		artifact.description = cleanUpText(commonItems::getString(stream));
	});
	artifactParser.registerKeyword("type", [&artifact](std::istream& stream) {
		artifact.type = commonItems::getString(stream);
	});
	artifactParser.registerKeyword("rarity", [&artifact](std::istream& stream) {
		artifact.rarity = commonItems::getString(stream);
	});
	artifactParser.registerKeyword("owner", [&artifact](std::istream& stream) {
		artifact.owner = commonItems::getLlong(stream);
	});
	artifactParser.registerKeyword("quality", [&artifact](std::istream& stream) {
		artifact.quality = commonItems::getInt(stream);
	});
	artifactParser.registerKeyword("history", [&historyParser](std::istream& stream) {
		historyParser.parseStream(stream);
	});
	artifactParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	commonItems::parser listParser;
	listParser.registerRegex(commonItems::integerRegex, [&](const std::string& idString, std::istream& stream) {
		const auto item = commonItems::stringOfItem(stream).getString();
		if (item.find('{') == std::string::npos)
			return; // 123=none
		artifact = Artifact();
		std::stringstream itemStream(item);
		artifactParser.parseStream(itemStream);
		artifacts.emplace(std::stoll(idString), artifact);
	});
	listParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	commonItems::parser sectionParser;
	sectionParser.registerKeyword("artifacts", [&listParser](std::istream& stream) {
		listParser.parseStream(stream);
	});
	sectionParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
	sectionParser.parseStream(theStream);
	Log(LogLevel::Info) << "<> " << artifacts.size() << " artifacts loaded.";
}
