#include "CK3CoatOfArmsManager.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "TitleManager/TitleManager.h"
#include <ranges>

void CK3::CoatOfArmsManager::loadCoats(std::istream& theStream, const commonItems::Color::Factory& colorFactory)
{
	registerKeys(colorFactory);
	parseStream(theStream);
	clearRegisteredKeywords();
	databaseParser.clearRegisteredKeywords();
}

void CK3::CoatOfArmsManager::registerKeys(const commonItems::Color::Factory& colorFactory)
{
	// coat_of_arms = { coat_of_arms_manager_name_map = { ... } coat_of_arms_manager_database = { 2 = { ... } } }
	registerKeyword("coat_of_arms_manager_database", [this](std::istream& theStream) {
		databaseParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	databaseParser.registerRegex(commonItems::integerRegex, [this, &colorFactory](const std::string& coatID, std::istream& theStream) {
		const auto newCoat = std::make_shared<CoatOfArms>(theStream, std::stoll(coatID), colorFactory);
		if (newCoat->foundScalar())
			return; // 123=none. Not a coat.
		coats[newCoat->getID()] = newCoat;
	});
	databaseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::shared_ptr<CK3::CoatOfArms> CK3::CoatOfArmsManager::getCoat(const long long theID) const
{
	if (const auto& coatItr = coats.find(theID); coatItr != coats.end())
		return coatItr->second;
	return nullptr;
}

void CK3::CoatOfArmsManager::linkParents(const TitleManager& titleManager) const
{
	// parent = "k_england" means "start from k_england's coat". Titles know their coat ID, so we go title -> coat ID -> coat.
	auto counter = 0;
	for (const auto& coat: coats | std::views::values)
	{
		if (!coat->getParentName())
			continue;
		const auto& title = titleManager.getTitle(*coat->getParentName());
		if (!title)
		{
			Log(LogLevel::Warning) << "Coat of arms " << coat->getID() << " has parent " << *coat->getParentName() << " which is undefined!";
			continue;
		}
		if (!title->getCoatID())
		{
			Log(LogLevel::Warning) << "Coat of arms " << coat->getID() << " has parent " << *coat->getParentName() << " which has no coat of its own!";
			continue;
		}
		const auto& parentCoat = getCoat(*title->getCoatID());
		if (!parentCoat)
		{
			Log(LogLevel::Warning) << "Coat of arms " << coat->getID() << " has parent " << *coat->getParentName() << " whose coat " << *title->getCoatID()
										  << " has no definition!";
			continue;
		}
		coat->setParent(parentCoat);
		++counter;
	}
	Log(LogLevel::Info) << "<> " << counter << " coats linked to their parents.";
}
