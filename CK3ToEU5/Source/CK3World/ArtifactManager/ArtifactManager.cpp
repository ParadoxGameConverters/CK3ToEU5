#include "ArtifactManager.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void CK3::ArtifactManager::loadArtifacts(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	artifactsParser.clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << artifacts.size() << " artifacts loaded.";
}

void CK3::ArtifactManager::registerKeys()
{
	registerKeyword("artifacts", [this](std::istream& theStream) {
		artifactsParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	artifactsParser.registerRegex(commonItems::integerRegex, [this](const std::string& artifactID, std::istream& theStream) {
		const Artifact newArtifact(theStream);
		if (newArtifact.foundScalar())
			return; // 123=none
		artifacts.emplace(std::stoll(artifactID), newArtifact);
	});
	artifactsParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
