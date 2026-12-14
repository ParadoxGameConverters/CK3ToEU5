#include "ArtManager.h"
#include "ArtifactManager/ArtifactManager.h"
#include "CharacterManager/CharacterManager.h"
#include "CountryManager/EU5Country.h"
#include "DiplomacyManager/DiplomacyManager.h"
#include "Log.h"
#include <algorithm>

void EU5::ArtManager::importArtifacts(const std::map<std::string, std::shared_ptr<Country>>& countries,
	 const CK3::ArtifactManager& artifactManager,
	 const mappers::ArtMapper& artMapper,
	 const date& conversionDate,
	 const date& startDate)
{
	const auto yearShift = CharacterManager::yearShift(conversionDate, startDate);
	const auto& characterTags = DiplomacyManager::getCharacterTags(countries);
	for (const auto& [id, artifact]: artifactManager.getArtifacts())
	{
		if (!artifact.getOwnerID() || !artMapper.isFineEnough(artifact.getRarity()))
			continue;
		const auto& tagItr = characterTags.find(*artifact.getOwnerID());
		if (tagItr == characterTags.end())
			continue; // Not a ruler's, or of a realm that didn't make it.
		const auto& type = artMapper.getEU5Type(artifact.getType());
		if (!type)
		{
			Log(LogLevel::Debug) << "Artifact " << id << " (" << artifact.getName() << ") is a " << artifact.getType() << ", which art_map.txt doesn't map.";
			continue;
		}
		const auto& capital = countries.at(tagItr->second)->getDetails().capital;
		if (capital.empty())
			continue;

		WorkOfArt work;
		work.type = *type;
		work.key = "ck3_artifact_" + std::to_string(id);
		work.location = capital;
		work.quality = std::clamp(artifact.getQuality(), 1, 100);
		work.creationDate = std::min(CharacterManager::shiftDate(artifact.getCreationDate().value_or(conversionDate), yearShift), startDate);
		worksOfArt.emplace_back(work);
		localizations[work.key]["english"] = artifact.getName().empty() ? artifact.getType() : artifact.getName();
		if (!artifact.getDescription().empty())
			localizations[work.key + "_desc"]["english"] = artifact.getDescription();
	}
	Log(LogLevel::Info) << "<> " << worksOfArt.size() << " artifacts of CK3's rulers become works of art.";
}
