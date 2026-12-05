#include "CK3CultureManager.h"
#include "CK3LocalizationLoader/CK3LocalizationLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <ranges>

void CK3::CultureManager::loadCultures(std::istream& theStream, const commonItems::Color::Factory& colorFactory)
{
	registerKeys(colorFactory);
	parseStream(theStream);
	clearRegisteredKeywords();
	culturesParser.clearRegisteredKeywords();
}

void CK3::CultureManager::registerKeys(const commonItems::Color::Factory& colorFactory)
{
	registerKeyword("cultures", [this](std::istream& theStream) {
		culturesParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	culturesParser.registerRegex(commonItems::integerRegex, [this, &colorFactory](const std::string& cultureID, std::istream& theStream) {
		const auto newCulture = std::make_shared<Culture>(theStream, std::stoll(cultureID), colorFactory);
		if (newCulture->foundScalar())
			return;
		cultures[newCulture->getID()] = newCulture;
	});
	culturesParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::shared_ptr<CK3::Culture> CK3::CultureManager::getCulture(const long long theID) const
{
	if (const auto& cultureItr = cultures.find(theID); cultureItr != cultures.end())
		return cultureItr->second;
	return nullptr;
}

void CK3::CultureManager::linkParents() const
{
	// Hybrids have two parents, divergences one. Base cultures may list theirs too (levantine came from arabic and so on).
	auto counter = 0;
	for (const auto& culture: cultures | std::views::values)
	{
		std::vector<std::shared_ptr<Culture>> parents;
		for (const auto parentID: culture->getParentIDs())
		{
			if (const auto& parent = getCulture(parentID); parent)
			{
				parents.emplace_back(parent);
				++counter;
			}
			else
				Log(LogLevel::Warning) << "Culture " << culture->getName() << " has parent culture " << parentID << " which has no definition!";
		}
		culture->setParents(parents);
	}
	Log(LogLevel::Info) << "<> " << counter << " parent cultures linked.";
}

void CK3::CultureManager::localizeCultures(const LocalizationLoader& localizationLoader) const
{
	// Base cultures localize by their key (akan: "Akan"). Dynamic ones were named in game, in the language the game ran in,
	// and that's the only name they have. English is the fallback for everyone, so that's where it goes.
	auto counter = 0;
	for (const auto& culture: cultures | std::views::values)
	{
		if (culture->getTemplate())
		{
			if (const auto& names = localizationLoader.getLocalizedNames(*culture->getTemplate()); names)
			{
				culture->setLocalizedNames(*names);
				++counter;
				continue;
			}
		}
		if (!culture->getName().empty())
		{
			culture->setLocalizedNames({{"english", culture->getName()}});
			++counter;
		}
		else
			Log(LogLevel::Warning) << "Culture " << culture->getID() << " has no name nor template. Someone was very funny.";
	}
	Log(LogLevel::Info) << "<> " << counter << " cultures localized.";
}
