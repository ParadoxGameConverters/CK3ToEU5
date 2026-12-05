#include "ConfederationManager.h"
#include "CharacterManager/CK3CharacterManager.h"
#include "CoatOfArmsManager/CK3CoatOfArmsManager.h"
#include "CommonRegexes.h"
#include "DynastyManager/CK3DynastyManager.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <ranges>

void CK3::ConfederationManager::loadConfederations(std::istream& theStream, const commonItems::Color::Factory& colorFactory)
{
	registerKeys(colorFactory);
	parseStream(theStream);
	clearRegisteredKeywords();
	databaseParser.clearRegisteredKeywords();
}

void CK3::ConfederationManager::registerKeys(const commonItems::Color::Factory& colorFactory)
{
	registerKeyword("database", [this](std::istream& theStream) {
		databaseParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	databaseParser.registerRegex(commonItems::integerRegex, [this, &colorFactory](const std::string& confederationID, std::istream& theStream) {
		const auto newConfederation = std::make_shared<Confederation>(theStream, std::stoll(confederationID), colorFactory);
		if (newConfederation->foundScalar())
			return;
		confederations[newConfederation->getID()] = newConfederation;
	});
	databaseParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::shared_ptr<CK3::Confederation> CK3::ConfederationManager::getConfederation(const long long theID) const
{
	if (const auto& confederationItr = confederations.find(theID); confederationItr != confederations.end())
		return confederationItr->second;
	return nullptr;
}

void CK3::ConfederationManager::linkCharacters(const CharacterManager& characterManager) const
{
	auto counter = 0;
	for (const auto& confederation: confederations | std::views::values)
	{
		std::map<long long, std::shared_ptr<Character>> members;
		for (const auto memberID: confederation->getMemberIDs())
		{
			if (const auto& member = characterManager.getCharacter(memberID); member)
				members.emplace(memberID, member);
			else
				Log(LogLevel::Warning) << "Confederation " << confederation->getName() << " has member " << memberID << " who has no definition!";
		}
		counter += static_cast<int>(members.size());
		confederation->setMembers(members);
	}
	Log(LogLevel::Info) << "<> " << counter << " confederation members linked.";
}

void CK3::ConfederationManager::linkHouses(const DynastyManager& dynastyManager) const
{
	auto counter = 0;
	for (const auto& confederation: confederations | std::views::values)
	{
		std::map<long long, std::shared_ptr<House>> houses;
		for (const auto houseID: confederation->getHouseIDs())
		{
			if (const auto& house = dynastyManager.getHouse(houseID); house)
				houses.emplace(houseID, house);
			else
				Log(LogLevel::Warning) << "Confederation " << confederation->getName() << " has house " << houseID << " which has no definition!";
		}
		counter += static_cast<int>(houses.size());
		confederation->setHouses(houses);
		if (confederation->isHouseBloc() && confederation->getLeaderID())
		{
			if (const auto& leader = dynastyManager.getHouse(*confederation->getLeaderID()); leader)
				confederation->setLeaderHouse(leader);
			else
				Log(LogLevel::Warning) << "Confederation " << confederation->getName() << " has leader house " << *confederation->getLeaderID()
											  << " which has no definition!";
		}
	}
	Log(LogLevel::Info) << "<> " << counter << " confederation houses linked.";
}

void CK3::ConfederationManager::linkCoats(const CoatOfArmsManager& coatManager) const
{
	auto counter = 0;
	for (const auto& confederation: confederations | std::views::values)
	{
		if (!confederation->getCoatID())
			continue;
		if (const auto& coat = coatManager.getCoat(*confederation->getCoatID()); coat)
		{
			confederation->setCoat(coat);
			++counter;
		}
		else
			Log(LogLevel::Warning) << "Confederation " << confederation->getName() << " has coat of arms " << *confederation->getCoatID()
										  << " which has no definition!";
	}
	Log(LogLevel::Info) << "<> " << counter << " confederation coats linked.";
}
