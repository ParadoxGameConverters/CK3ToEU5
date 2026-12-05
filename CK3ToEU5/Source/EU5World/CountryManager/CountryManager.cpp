#include "CountryManager.h"
#include "CharacterManager/CK3Character.h"
#include "CultureManager/CK3Culture.h"
#include "Log.h"
#include "ProvinceManager/CK3Province.h"
#include "ReligionManager/CK3Faith.h"
#include "ReligionManager/CK3Rite.h"
#include "TitleManager/Title.h"
#include <ranges>

namespace
{
const std::set<std::string> genderLaws{"male_only_law", "male_preference_law", "equal_law", "female_preference_law", "female_only_law"};
}

void EU5::CountryManager::importCK3Realms(const std::map<std::string, std::shared_ptr<CK3::Title>>& independentTitles,
	 mappers::TitleTagMapper& titleTagMapper,
	 const mappers::ProvinceMapper& provinceMapper)
{
	Log(LogLevel::Info) << "-> Making countries of CK3's realms.";
	for (const auto& [name, title]: independentTitles)
	{
		if (!title || title->getOwnedDFCounties().empty())
			continue; // Titular, or a landless adventurer. Neither has a place on EU5's map.

		const auto& capital = getCapitalLocation(*title, provinceMapper);
		const auto& tag = titleTagMapper.getTagForTitle(name, capital.value_or(""));
		if (!tag)
		{
			Log(LogLevel::Warning) << "No tag for " << name << ". It will not be a country.";
			continue;
		}
		if (countries.contains(*tag))
		{
			Log(LogLevel::Warning) << name << " got " << *tag << ", which " << countries.at(*tag)->getSourceTitle()->getName() << " already has. Skipping it.";
			continue;
		}
		const auto country = std::make_shared<Country>(*tag);
		country->setSourceTitle(title);
		countries.emplace(*tag, country);
		if (capital)
			wantedCapitals.emplace(*tag, *capital);
	}
	Log(LogLevel::Info) << "<> " << countries.size() << " realms made countries.";
}

std::optional<std::string> EU5::CountryManager::getCapitalLocation(const CK3::Title& title, const mappers::ProvinceMapper& provinceMapper)
{
	// The capital county's capital barony, or any barony of it that lands somewhere.
	const auto& county = title.getCapital();
	if (!county)
		return std::nullopt;
	std::optional<std::string> fallback;
	for (const auto& barony: county->getDJVassals() | std::views::values)
	{
		if (!barony || !barony->getProvince())
			continue;
		const auto& locations = provinceMapper.getEU5Locations(barony->getProvince()->getID());
		if (locations.empty())
			continue;
		if (barony->isCountyCapitalBarony())
			return locations.front();
		if (!fallback)
			fallback = locations.front();
	}
	return fallback;
}

void EU5::CountryManager::dropLandless()
{
	// A count whose county went to someone else's location, or onto wasteland. Expected, and nothing anyone can act on.
	const auto dropped = std::erase_if(countries, [](const auto& country) {
		if (!country.second->getLocations().empty())
			return false;
		Log(LogLevel::Debug) << country.first << " (" << country.second->getSourceTitle()->getName() << ") got no location in the end.";
		return true;
	});
	if (dropped > 0)
		Log(LogLevel::Info) << "<> " << dropped << " realms got no location in the end and will not be countries.";
}

std::set<std::string> EU5::CountryManager::getTags() const
{
	const auto& tags = countries | std::views::keys;
	return {tags.begin(), tags.end()};
}

std::set<std::string> EU5::CountryManager::getCapitals() const
{
	std::set<std::string> capitals;
	for (const auto& country: countries | std::views::values)
		if (!country->getDetails().capital.empty())
			capitals.emplace(country->getDetails().capital);
	return capitals;
}

std::string EU5::CountryManager::pickCapital(const std::string& wantedCapital, const std::set<std::string>& ownedLocations)
{
	if (ownedLocations.contains(wantedCapital))
		return wantedCapital;
	if (ownedLocations.empty())
		return {};
	return *ownedLocations.begin();
}

std::optional<std::string> EU5::CountryManager::pickHeirSelection(const std::set<std::string>& laws, const mappers::SuccessionMapper& successionMapper)
{
	std::string genderLaw;
	for (const auto& law: laws)
		if (genderLaws.contains(law))
			genderLaw = law;
	for (const auto& law: laws)
		if (!genderLaws.contains(law))
			if (const auto& match = successionMapper.getHeirSelection(law, genderLaw))
				return match;
	return std::nullopt;
}

std::string EU5::CountryManager::getTier(const CK3::Title& title)
{
	switch (title.getLevel())
	{
		case CK3::LEVEL::BARONY:
			return "barony";
		case CK3::LEVEL::COUNTY:
			return "county";
		case CK3::LEVEL::DUCHY:
			return "duchy";
		case CK3::LEVEL::KINGDOM:
			return "kingdom";
		case CK3::LEVEL::EMPIRE:
			return "empire";
		case CK3::LEVEL::HEGEMONY:
			return "hegemony";
	}
	return "county";
}

void EU5::CountryManager::convertCountries(const LocationManager& locationManager,
	 const mappers::CountryRankMapper& countryRankMapper,
	 const mappers::GovernmentMapper& governmentMapper,
	 const mappers::SuccessionMapper& successionMapper,
	 CultureManager& cultureManager,
	 const RegionManager& regionManager)
{
	Log(LogLevel::Info) << "-> Dressing up the countries.";
	for (const auto& [tag, country]: countries)
	{
		const auto& title = country->getSourceTitle();
		auto& details = country->getDetails();
		details.capital = pickCapital(wantedCapitals.contains(tag) ? wantedCapitals.at(tag) : std::string(), country->getLocations());
		details.rank = countryRankMapper.getEU5CountryRank(getTier(*title)).value_or("rank_county");
		details.color = title->getColor();

		const auto& government = governmentMapper.matchGovernment(title->getHolderGovernment(), title->getName());
		if (government)
		{
			details.governmentType = government->getEU5GovernmentType();
			details.reforms.insert(government->getReforms().begin(), government->getReforms().end());
			details.heirSelection = government->getHeirSelection().value_or("");
		}
		else
			Log(LogLevel::Warning) << tag << ": no government for " << title->getName() << "'s " << title->getHolderGovernment() << ". EU5 will pick one.";
		// The title's own succession law knows better than a default, unless the title's own government link says otherwise.
		if (!government || !government->getCK3Title())
			if (const auto& heirSelection = pickHeirSelection(title->getLaws(), successionMapper))
				details.heirSelection = *heirSelection;

		// The ruler's faith and culture are the country's. Failing that, its people's.
		if (const auto& holder = title->getHolder())
		{
			if (const auto& rite = holder->getRite(); rite && rite->getFaith())
				details.religion = cultureManager.matchReligion(*rite->getFaith()).value_or("");
			if (const auto& culture = holder->getCulture(); culture && !details.capital.empty())
				details.culture =
					 cultureManager.matchCulture(*culture, details.religion, LocationManager::getGeography(details.capital, regionManager), tag).value_or("");
		}
		if ((details.culture.empty() || details.religion.empty()) && locationManager.getLocations().contains(details.capital))
		{
			const auto& pops = locationManager.getLocations().at(details.capital)->getPops();
			const auto& biggest = std::ranges::max_element(pops, {}, &Pop::size);
			if (biggest != pops.end())
			{
				if (details.culture.empty())
					details.culture = biggest->culture;
				if (details.religion.empty())
					details.religion = biggest->religion;
			}
		}
		if (details.culture.empty() || details.religion.empty())
			Log(LogLevel::Warning) << tag << " (" << title->getName() << ") has no culture or no religion. EU5 will be upset.";

		for (const auto& [language, name]: title->getLocalizedNames())
			details.names.emplace(language, name);
		for (const auto& [language, adjective]: title->getLocalizedAdjectives())
			details.adjectives.emplace(language, adjective);
	}
	Log(LogLevel::Info) << "<> " << countries.size() << " countries dressed.";
}

EU5::Localizations EU5::CountryManager::getLocalizations() const
{
	Localizations localizations;
	for (const auto& [tag, country]: countries)
	{
		if (!country->getDetails().names.empty())
			localizations.emplace(tag, country->getDetails().names);
		if (!country->getDetails().adjectives.empty())
			localizations.emplace(tag + "_ADJ", country->getDetails().adjectives);
	}
	return localizations;
}
