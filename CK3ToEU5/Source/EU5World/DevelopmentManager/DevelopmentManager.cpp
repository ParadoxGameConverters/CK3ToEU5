#include "DevelopmentManager.h"
#include "Log.h"
#include <cmath>
#include <format>

void EU5::DevelopmentManager::loadVanillaFormula(const VanillaBlock& formula)
{
	vanillaTerms.clear();
	vanillaValues.clear();
	locationTerms.clear();

	for (const auto& [key, raw]: formula.getItems())
	{
		const auto& value = formula.getValue(key);
		if (!value)
		{
			Log(LogLevel::Warning) << "Development term " << key << " is not a simple value. Dropping it.";
			continue;
		}
		try
		{
			vanillaValues[key] = std::stod(*value);
			vanillaTerms.emplace_back(key, *value);
		}
		catch (const std::exception&)
		{
			Log(LogLevel::Warning) << "Development term " << key << " = " << *value << " is not a number. Dropping it.";
		}
	}
}

double EU5::DevelopmentManager::getTerm(const std::string& key) const
{
	if (const auto& value = vanillaValues.find(key); value != vanillaValues.end())
		return value->second;
	return 0.0;
}

double EU5::DevelopmentManager::getGeographicDevelopment(const std::string& location, const RegionManager& regionManager) const
{
	double development = 0.0;
	for (const auto& parent:
		 {regionManager.getParentRegionName(location), regionManager.getParentAreaName(location), regionManager.getParentProvinceName(location)})
		if (parent)
			development += getTerm(*parent);

	if (const auto& ours = locationTerms.find(location); ours != locationTerms.end())
		return development + ours->second;
	return development + getTerm(location);
}

void EU5::DevelopmentManager::setGeographicDevelopment(const std::string& location, const double geographicDevelopment, const RegionManager& regionManager)
{
	if (!regionManager.locationIsValid(location))
	{
		Log(LogLevel::Warning) << "Cannot set development for " << location << ", it is not on EU5's map.";
		return;
	}

	double parents = 0.0;
	for (const auto& parent:
		 {regionManager.getParentRegionName(location), regionManager.getParentAreaName(location), regionManager.getParentProvinceName(location)})
		if (parent)
			parents += getTerm(*parent);

	locationTerms[location] = geographicDevelopment - parents;
}

std::vector<std::pair<std::string, std::string>> EU5::DevelopmentManager::getFormula() const
{
	std::vector<std::pair<std::string, std::string>> formula;
	for (const auto& [key, value]: vanillaTerms)
		if (!locationTerms.contains(key))
			formula.emplace_back(key, value);

	for (const auto& [location, term]: locationTerms)
	{
		const auto rounded = std::round(term * 100.0) / 100.0;
		if (rounded == 0.0)
			continue;
		auto text = std::format("{:.2f}", rounded);
		text.erase(text.find_last_not_of('0') + 1);
		if (text.back() == '.')
			text.pop_back();
		formula.emplace_back(location, text);
	}
	return formula;
}
