#include "EU5World.h"
#include "Log.h"
#include <ranges>

EU5::World::World(const Configuration& configuration, const CK3::World& sourceWorld)
{
	Log(LogLevel::Info) << "*** Hello EU5, let's get painting. ***";
	Log(LogLevel::Progress) << "45 %";

	loadEU5Installation(configuration);
	Log(LogLevel::Progress) << "55 %";

	// Here CK3's realms become countries, its counties locations. What they take, vanilla loses.
	std::set<std::string> convertedLocations;
	std::set<std::string> reservedTags;
	Log(LogLevel::Progress) << "70 %";

	assignDiscovery(convertedLocations, configuration.configBlock.discoveredBy);
	importVanillaWorld(convertedLocations, reservedTags);
	currentAge = ageLoader.getAgeForDate(startDate);
	Log(LogLevel::Info) << "<> The world starts on " << startDate << ", in " << currentAge << ".";
	Log(LogLevel::Progress) << "75 %";

	Log(LogLevel::Info) << "*** Goodbye, EU5, and enjoy the ages to come. ***";
	Log(LogLevel::Progress) << "76 %";
}

void EU5::World::loadEU5Installation(const Configuration& configuration)
{
	Log(LogLevel::Info) << "-> Loading EU5 installation.";
	eu5FS = commonItems::ModFilesystem(configuration.getEU5Path(), {});

	regionManager.loadRegions(eu5FS);
	defaultMapParser.loadDefaultMap(eu5FS);
	namedColorLoader.loadNamedColors(eu5FS);
	cultureLoader.loadCultures(eu5FS, namedColorLoader.getColorFactory());
	cultureLoader.loadNativeCultures(eu5FS);
	religionLoader.loadReligions(eu5FS, namedColorLoader.getColorFactory());
	countrySetupLoader.loadCountrySetups(eu5FS, namedColorLoader.getColorFactory());
	localizationLoader.loadLocalizations(eu5FS);
	ageLoader.loadAges(eu5FS);
	vanillaSetup.loadVanillaSetup(eu5FS);
	developmentManager.loadVanillaFormula(vanillaSetup.getDevelopment());
	discoveryManager.loadVanillaDiscovery(vanillaSetup.getCountries()); // before CK3 cuts into them
}

void EU5::World::importVanillaWorld(const std::set<std::string>& convertedLocations, const std::set<std::string>& reservedTags)
{
	// Whatever CK3 didn't reach stays as Paradox made it.
	const auto& keptTags = vanillaSetup.filterSetup(convertedLocations, reservedTags);
	for (const auto& [tag, vanillaCountry]: vanillaSetup.getCountries())
	{
		if (!keptTags.contains(tag) || countries.contains(tag))
			continue;
		const auto country = std::make_shared<Country>(tag);
		country->setVanillaCountry(vanillaCountry);
		country->setLocations(vanillaCountry.getLocations());
		countries.emplace(tag, country);
	}
	Log(LogLevel::Info) << "<> " << keptTags.size() << " vanilla countries stand outside CK3's map.";
}

void EU5::World::assignDiscovery(const std::set<std::string>& convertedLocations, const Configuration::DISCOVEREDBY discoveredBy)
{
	Log(LogLevel::Info) << "-> Sharing out what the world knew.";
	discoveryManager.loadCK3Map(convertedLocations, regionManager);
	for (const auto& country: countries | std::views::values)
	{
		if (country->isVanilla())
			continue; // They know what they always knew.
		country->getDetails().discovery = discoveryManager.getDiscovery(country->getLocations(), country->getDetails().capital, discoveredBy);
	}
	Log(LogLevel::Info) << "<> CK3's map spans " << discoveryManager.getCK3Regions().size() << " EU5 regions.";
}
