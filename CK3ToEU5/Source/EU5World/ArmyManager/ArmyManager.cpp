#include "ArmyManager.h"
#include "CharacterManager/CK3Character.h"
#include "CountryManager/EU5Country.h"
#include "Log.h"
#include "MilitaryManager/MilitaryManager.h"
#include "TitleManager/Title.h"
#include <algorithm>

int EU5::ArmyManager::menToSubunits(const int men)
{
	if (men <= 0)
		return 0;
	return std::clamp((men + menPerSubunit / 2) / menPerSubunit, 1, maxSubunits);
}

std::string EU5::ArmyManager::pickUnitType(const std::string& governmentType)
{
	// Footmen are everyone's default infantry, except hordes', who can't have them.
	if (governmentType == "steppe_horde")
		return "a_horsemen";
	return "a_footmen";
}

void EU5::ArmyManager::importArmies(const std::map<std::string, std::shared_ptr<Country>>& countries, const CK3::MilitaryManager& militaryManager)
{
	Log(LogLevel::Info) << "-> Marching out the armies of those at war.";
	auto subunits = 0;
	for (const auto& [tag, country]: countries)
	{
		const auto& title = country->getSourceTitle();
		if (!title || !title->getHolder())
			continue;
		const auto holderID = title->getHolder()->getID();
		if (!militaryManager.isAtWar(holderID))
			continue;
		const auto& details = country->getDetails();
		if (details.capital.empty())
		{
			Log(LogLevel::Warning) << tag << " is at war but has no capital to muster an army in.";
			continue;
		}
		const auto count = menToSubunits(militaryManager.getRaisedMen(holderID));
		if (!count)
			continue; // At war, but nobody in the field.
		armies.emplace_back(Army{tag, details.capital, pickUnitType(details.governmentType), count});
		subunits += count;
	}
	Log(LogLevel::Info) << "<> " << armies.size() << " armies with " << subunits << " subunits in the field.";
}
