#include "CK3TraitLoader.h"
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
		std::optional<int> explicitIndex;
		parser traitParser;
		traitParser.registerKeyword("index", [&explicitIndex](std::istream& indexStream) {
			explicitIndex = commonItems::getInt(indexStream);
		});
		traitParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
		traitParser.parseStream(theStream);

		if (explicitIndex)
		{
			traits[*explicitIndex] = traitName; // overriding whatever was there.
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
