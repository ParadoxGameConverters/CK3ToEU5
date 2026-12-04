#include "ProvinceMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "OSCompatibilityLayer.h"
#include "ParserHelpers.h"

void mappers::ProvinceMapper::loadProvinceMappings(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing province mapping rules from " << filePath.string() << ".";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	createMappings();
	Log(LogLevel::Info) << "<> " << mappings.size() << " rules loaded.";
}

void mappers::ProvinceMapper::loadProvinceMappings(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	createMappings();
}

void mappers::ProvinceMapper::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& unused, std::istream& theStream) {
		// We support only a single, current version, so eu4-vic2 style multiple versions
		// have been cut. There should only be a single, 0.0.0={} block inside province_mappings.txt
		if (mappings.empty())
			mappings = ProvinceMappingsVersion(theStream).getMappings();
		else
			commonItems::ignoreItem(unused, theStream);
	});
}

std::filesystem::path mappers::ProvinceMapper::getMappingsFileForMods(const std::filesystem::path& configurablesFolder, const Mods& theMods)
{
	for (const auto& mod: theMods)
	{
		// A mod named "" would find "_province_mappings.txt", which is nobody's file. Don't.
		if (mod.name.empty())
			continue;
		const auto modFile = configurablesFolder / (mod.name + "_province_mappings.txt");
		if (commonItems::DoesFileExist(modFile))
		{
			Log(LogLevel::Info) << ">> Found matching province mappings for mod [" << mod.name << "], loading those.";
			return modFile;
		}
	}
	return configurablesFolder / "province_mappings.txt";
}

void mappers::ProvinceMapper::createMappings()
{
	for (const auto& mapping: mappings)
	{
		// fix deliberate errors where we leave mappings without keys (wastelands and lakes come to mind):
		if (mapping.getCK3Provinces().empty() || mapping.getEU5Locations().empty())
			continue;

		for (const auto ck3ID: mapping.getCK3Provinces())
		{
			// First link wins. A province in two links is a mapping error, but not one worth dying over.
			if (CK3ToEU5LocationMap.contains(ck3ID))
			{
				Log(LogLevel::Warning) << "Province mappings: CK3 province " << ck3ID << " is in more than one link, using the first one.";
				continue;
			}
			CK3ToEU5LocationMap.emplace(ck3ID, mapping.getEU5Locations());
		}
		for (const auto& eu5Name: mapping.getEU5Locations())
		{
			if (eu5Name.empty())
				continue;
			if (EU5ToCK3ProvinceMap.contains(eu5Name))
			{
				Log(LogLevel::Warning) << "Province mappings: EU5 location " << eu5Name << " is in more than one link, using the first one.";
				continue;
			}
			EU5ToCK3ProvinceMap.emplace(eu5Name, mapping.getCK3Provinces());
		}
	}
}

std::vector<std::string> mappers::ProvinceMapper::getEU5Locations(const int ck3ProvinceID) const
{
	if (const auto& locationsItr = CK3ToEU5LocationMap.find(ck3ProvinceID); locationsItr != CK3ToEU5LocationMap.end())
		return locationsItr->second;

	// We must not show fear here. Parent is likely iterating over all CK3 provinces. Play dead, they will go away.
	return {};
}

std::vector<int> mappers::ProvinceMapper::getCK3Provinces(const std::string& eu5Location) const
{
	if (const auto& provincesItr = EU5ToCK3ProvinceMap.find(eu5Location); provincesItr != EU5ToCK3ProvinceMap.end())
		return provincesItr->second;

	return {};
}
