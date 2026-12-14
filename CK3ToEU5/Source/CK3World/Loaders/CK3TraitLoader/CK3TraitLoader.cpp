#include "CK3TraitLoader.h"
#include "CK3Trait.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void CK3::TraitLoader::loadTraits(const commonItems::ModFilesystem& modFS)
{
	registerKeys();
	for (const auto& file: modFS.GetAllFilesInFolder("common/traits"))
	{
		if (file.extension() != ".txt")
			continue;
		parseFile(file);
	}
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << traits.size() << " traits loaded.";
}

void CK3::TraitLoader::loadTraits(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::TraitLoader::registerKeys()
{
	registerRegex("@.*", commonItems::ignoreItem);
	registerRegex(commonItems::catchallRegex, [this](const std::string& traitName, std::istream& theStream) {
		const Trait newTrait(theStream);
		if (newTrait.getIndex())
		{
			traits[*newTrait.getIndex()] = traitName; // overriding whatever was there.
		}
		else
		{
			traits[index] = traitName;
			++index;
		}
	});
}

std::optional<std::string> CK3::TraitLoader::getTraitForID(const int theID) const
{
	if (const auto& traitItr = traits.find(theID); traitItr != traits.end())
		return traitItr->second;
	return std::nullopt;
}
