#include "CountyManager.h"
#include "CommonRegexes.h"
#include "CultureManager/CK3CultureManager.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "ReligionManager/CK3ReligionManager.h"
#include <ranges>

void CK3::CountyManager::loadCounties(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	countiesParser.clearRegisteredKeywords();
}

void CK3::CountyManager::registerKeys()
{
	registerKeyword("counties", [this](std::istream& theStream) {
		countiesParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	countiesParser.registerRegex(commonItems::catchallRegex, [this](const std::string& countyName, std::istream& theStream) {
		const auto newCounty = std::make_shared<CountyDetail>(theStream, countyName);
		if (newCounty->foundScalar())
			return;
		counties[countyName] = newCounty;
	});
}

std::shared_ptr<CK3::CountyDetail> CK3::CountyManager::getCounty(const std::string& countyName) const
{
	if (const auto& countyItr = counties.find(countyName); countyItr != counties.end())
		return countyItr->second;
	return nullptr;
}

void CK3::CountyManager::linkCultures(const CultureManager& cultureManager) const
{
	auto counter = 0;
	for (const auto& county: counties | std::views::values)
	{
		if (!county->getCultureID())
			continue;
		if (const auto& culture = cultureManager.getCulture(*county->getCultureID()); culture)
		{
			county->setCulture(culture);
			++counter;
		}
		else
		{
			Log(LogLevel::Warning) << "County " << county->getName() << " has culture " << *county->getCultureID() << " which has no definition!";
			county->resetCultureID();
		}
	}
	Log(LogLevel::Info) << "<> " << counter << " counties got their cultures.";
}

void CK3::CountyManager::linkRites(const ReligionManager& religionManager) const
{
	auto counter = 0;
	for (const auto& county: counties | std::views::values)
	{
		if (!county->getRiteID())
			continue;
		if (const auto& rite = religionManager.getRite(*county->getRiteID()); rite)
		{
			county->setRite(rite);
			++counter;
		}
		else
		{
			Log(LogLevel::Warning) << "County " << county->getName() << " has rite " << *county->getRiteID() << " which has no definition!";
			county->resetRiteID();
		}
	}
	Log(LogLevel::Info) << "<> " << counter << " counties got their rites.";
}
