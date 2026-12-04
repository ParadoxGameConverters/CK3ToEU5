#include "CK3Province.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <cctype>

namespace
{
constexpr long long emptySlot = 4294967295; // CK3 marks empty district and building slots with -1 as unsigned.
}

CK3::Province::Province(std::istream& theStream, const int theID): ID(theID)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::Province::registerKeys()
{
	registerKeyword("holding", [this](std::istream& theStream) {
		// The holding block has its own keys, but nothing clashes with ours, so a bit of recursion is good for sanity.
		parseStream(theStream);
	});
	registerKeyword("type", [this](std::istream& theStream) {
		holdingType = commonItems::getString(theStream);
	});
	registerKeyword("districts", [this](std::istream& theStream) {
		for (const auto districtID: commonItems::getLlongs(theStream))
			if (districtID != emptySlot)
				districtIDs.emplace_back(districtID);
	});
	// The holding itself and the specialized districts sit outside the regular districts={} list.
	registerRegex(R"(holding_district|resource_district|special_district|great_district|entrepot_district|trade_post_district|duchy_capital_district)",
		 [this](const std::string& unused, std::istream& theStream) {
			 if (const auto districtID = commonItems::getLlong(theStream); districtID != emptySlot)
				 districtIDs.emplace_back(districtID);
		 });
	registerKeyword("province_size_level", [this](std::istream& theStream) {
		provinceSize = commonItems::getInt(theStream);
	});
	registerKeyword("fort_level", [this](std::istream& theStream) {
		fortLevel = commonItems::getInt(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void CK3::Province::addBuilding(const std::string& building)
{
	// Leveled buildings end with their level (castle_01, local_bailiffs_2). Unique ones (generic_university, saint_catherine) don't.
	const auto pos = building.find_last_of('_');
	if (pos != std::string::npos && pos + 1 < building.size() && std::isdigit(static_cast<unsigned char>(building[pos + 1])))
		buildings.insert(building);
	else
		specialBuildings.emplace_back(building);
}

int CK3::Province::getBuildingLevel(const std::string& building)
{
	const auto pos = building.find_last_of('_');
	if (pos == std::string::npos)
		return 0;
	const auto levelString = building.substr(pos + 1);
	try
	{
		return std::stoi(levelString);
	}
	catch (const std::exception&)
	{
		Log(LogLevel::Warning) << "Building " << building << " has an unreadable level: " << levelString << ". Counting it as 1.";
		return 1;
	}
}

int CK3::Province::countBuildings() const
{
	// As CK3ToEU4 did before 1.21: every level counts, and a province with any number of special buildings gets one point for it.
	auto totalBuildings = 0;
	for (const auto& building: buildings)
		totalBuildings += getBuildingLevel(building);
	if (!specialBuildings.empty())
		++totalBuildings;
	return totalBuildings;
}
