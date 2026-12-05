#include "RegionManager.h"
#include "CommonFunctions.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <fstream>
#include <ranges>

void EU5::RegionManager::loadRegions(const commonItems::ModFilesystem& modFS)
{
	const auto& definitionsFile = modFS.GetActualFileLocation("in_game/map_data/definitions.txt");
	if (!definitionsFile)
		throw std::runtime_error("There is no in_game/map_data/definitions.txt! We can't place anything without it.");
	std::ifstream defStream(*definitionsFile);
	if (!defStream.is_open())
		throw std::runtime_error("Could not open " + definitionsFile->string() + "!");
	loadRegions(defStream);
	defStream.close();

	Log(LogLevel::Info) << "<> " << continents.size() << " continents, " << superRegions.size() << " superregions, " << regions.size() << " regions, "
							  << areas.size() << " areas, " << provinces.size() << " provinces and " << locationParents.size() << " locations loaded.";
}

void EU5::RegionManager::loadRegions(std::istream& theStream)
{
	commonItems::absorbBOM(theStream); // Otherwise the first continent drags the BOM into her name and nobody knows her.
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::RegionManager::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& continentName, std::istream& theStream) {
		const auto newContinent = std::make_shared<Continent>(theStream);
		continents.emplace(continentName, newContinent);
		indexContinent(continentName, *newContinent);
	});
}

void EU5::RegionManager::indexContinent(const std::string& continentName, const Continent& continent)
{
	for (const auto& [superRegionName, superRegion]: continent.getSuperRegions())
	{
		superRegions.emplace(superRegionName, superRegion);
		for (const auto& [regionName, region]: superRegion->getRegions())
		{
			regions.emplace(regionName, region);
			for (const auto& [areaName, area]: region->getAreas())
			{
				areas.emplace(areaName, area);
				for (const auto& [provinceName, province]: area->getProvinces())
				{
					provinces.emplace(provinceName, province);
					for (const auto& location: province->getLocations())
					{
						if (locationParents.contains(location))
							Log(LogLevel::Warning) << "Location " << location << " is defined twice, in " << locationParents.at(location).province << " and "
														  << provinceName << ". The first one wins.";
						else
							locationParents.emplace(location, Parents{provinceName, areaName, regionName, superRegionName, continentName});
					}
				}
			}
		}
	}
}

bool EU5::RegionManager::locationIsInRegion(const std::string& location, const std::string& regionName) const
{
	const auto& parentsItr = locationParents.find(location);
	if (parentsItr == locationParents.end())
		return false;
	const auto& parents = parentsItr->second;

	// "Regions" are such a fluid term. Configurables use whatever level suits them, and sometimes a single location.
	return parents.region == regionName || parents.superRegion == regionName || parents.area == regionName || parents.continent == regionName ||
			 parents.province == regionName || location == regionName;
}

bool EU5::RegionManager::regionNameIsValid(const std::string& regionName) const
{
	return regions.contains(regionName) || superRegions.contains(regionName) || areas.contains(regionName) || provinces.contains(regionName) ||
			 continents.contains(regionName) || locationParents.contains(regionName);
}

std::optional<std::string> EU5::RegionManager::getParentProvinceName(const std::string& location) const
{
	if (const auto& parentsItr = locationParents.find(location); parentsItr != locationParents.end())
		return parentsItr->second.province;
	Log(LogLevel::Warning) << "Location " << location << " has no parent province name!";
	return std::nullopt;
}

std::optional<std::string> EU5::RegionManager::getParentAreaName(const std::string& location) const
{
	if (const auto& parentsItr = locationParents.find(location); parentsItr != locationParents.end())
		return parentsItr->second.area;
	Log(LogLevel::Warning) << "Location " << location << " has no parent area name!";
	return std::nullopt;
}

std::optional<std::string> EU5::RegionManager::getParentRegionName(const std::string& location) const
{
	if (const auto& parentsItr = locationParents.find(location); parentsItr != locationParents.end())
		return parentsItr->second.region;
	Log(LogLevel::Warning) << "Location " << location << " has no parent region name!";
	return std::nullopt;
}

std::optional<std::string> EU5::RegionManager::getParentSuperRegionName(const std::string& location) const
{
	if (const auto& parentsItr = locationParents.find(location); parentsItr != locationParents.end())
		return parentsItr->second.superRegion;
	Log(LogLevel::Warning) << "Location " << location << " has no parent superregion name!";
	return std::nullopt;
}

std::optional<std::string> EU5::RegionManager::getParentContinentName(const std::string& location) const
{
	if (const auto& parentsItr = locationParents.find(location); parentsItr != locationParents.end())
		return parentsItr->second.continent;
	Log(LogLevel::Warning) << "Location " << location << " has no parent continent name!";
	return std::nullopt;
}

std::set<std::string> EU5::RegionManager::getLocationsInProvince(const std::string& provinceName) const
{
	if (const auto& provinceItr = provinces.find(provinceName); provinceItr != provinces.end())
		return provinceItr->second->getLocations();
	return {};
}
