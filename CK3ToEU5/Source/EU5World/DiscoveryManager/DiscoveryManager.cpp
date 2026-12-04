#include "DiscoveryManager.h"
#include "Log.h"

void EU5::DiscoveryManager::loadVanillaDiscovery(const std::map<std::string, VanillaCountry>& vanillaCountries)
{
	vanillaOwners.clear();
	vanillaDiscoveries.clear();

	for (const auto& [tag, country]: vanillaCountries)
	{
		for (const auto& location: country.getLocations())
			vanillaOwners.emplace(location, tag); // The first one to list it keeps it. Vanilla doesn't list a location twice.
		if (!country.getDiscovery().empty())
			vanillaDiscoveries.emplace(tag, country.getDiscovery());
	}
	Log(LogLevel::Info) << "<> " << vanillaDiscoveries.size() << " vanilla countries know something of the world.";
}

void EU5::DiscoveryManager::loadCK3Map(const std::set<std::string>& convertedLocations, const RegionManager& regionManager)
{
	ck3Regions.clear();
	const auto& locationParents = regionManager.getLocationParents();
	for (const auto& location: convertedLocations)
		if (const auto& parents = locationParents.find(location); parents != locationParents.end() && !parents->second.region.empty())
			ck3Regions.emplace(parents->second.region);
}

EU5::Discovery EU5::DiscoveryManager::getVanillaOwnersDiscovery(const std::string& location) const
{
	const auto& owner = vanillaOwners.find(location);
	if (owner == vanillaOwners.end())
		return {};
	const auto& discovery = vanillaDiscoveries.find(owner->second);
	if (discovery == vanillaDiscoveries.end())
		return {};
	return discovery->second;
}

EU5::Discovery EU5::DiscoveryManager::getDiscovery(const std::set<std::string>& locations,
	 const std::string& capital,
	 const Configuration::DISCOVEREDBY discoveredBy) const
{
	auto discovery = getVanillaOwnersDiscovery(capital);
	if (discovery.empty())
	{
		// The capital was nobody's in vanilla (or knew nothing). Then we know what everyone who held our lands knew.
		for (const auto& location: locations)
			discovery.add(getVanillaOwnersDiscovery(location));
	}

	if (discoveredBy == Configuration::DISCOVEREDBY::Dynamic && !ck3Regions.empty())
		discovery.lists["discovered_regions"].insert(ck3Regions.begin(), ck3Regions.end());

	return discovery;
}
