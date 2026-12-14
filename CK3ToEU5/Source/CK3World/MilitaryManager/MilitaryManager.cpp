#include "MilitaryManager.h"
#include "Army.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "Opinion.h"
#include "ParserHelpers.h"
#include "Regiment.h"
#include "Relation.h"
#include "Unit.h"
#include <algorithm>

void CK3::MilitaryManager::loadUnits(std::istream& theStream)
{
	registerUnitKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << unitOwners.size() << " units on the map.";
}

void CK3::MilitaryManager::loadArmies(std::istream& theStream)
{
	registerArmyKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	regimentsParser.clearRegisteredKeywords();
	armiesParser.clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << armyUnits.size() << " armies raised.";
}

void CK3::MilitaryManager::loadWars(std::istream& theStream)
{
	registerWarKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	warsParser.clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << wars.size() << " wars, " << belligerents.size() << " characters fighting in them.";
}

void CK3::MilitaryManager::loadRelations(std::istream& theStream)
{
	registerRelationKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << alliances.size() << " alliances and " << truces.size() << " truces between characters.";
}

void CK3::MilitaryManager::loadOpinions(std::istream& theStream)
{
	registerOpinionKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << scriptedRelations.size() << " characters feel strongly about someone.";
}

void CK3::MilitaryManager::registerUnitKeys()
{
	registerRegex(commonItems::integerRegex, [this](const std::string& unitID, std::istream& theStream) {
		if (const Unit unit(theStream); unit.getOwnerID())
			unitOwners.emplace(std::stoll(unitID), *unit.getOwnerID());
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void CK3::MilitaryManager::registerArmyKeys()
{
	registerKeyword("army_regiments", [this](std::istream& theStream) {
		regimentsParser.parseStream(theStream);
	});
	registerKeyword("armies", [this](std::istream& theStream) {
		armiesParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	regimentsParser.registerRegex(commonItems::integerRegex, [this](const std::string& unused, std::istream& theStream) {
		if (const Regiment regiment(theStream); regiment.getArmyID() && regiment.getMen() > 0)
			armyMen[*regiment.getArmyID()] += regiment.getMen();
	});
	regimentsParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	armiesParser.registerRegex(commonItems::integerRegex, [this](const std::string& armyID, std::istream& theStream) {
		if (const Army army(theStream); army.getUnitID())
			armyUnits.emplace(std::stoll(armyID), *army.getUnitID());
	});
	armiesParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void CK3::MilitaryManager::registerWarKeys()
{
	// 1929379842={ attacker={ participants={ { character=271056 } { character=134282902 } } } defender={ ... } start_date=1325.5.1
	//   casus_belli={ type=individual_county_de_jure_cb targeted_titles={ 17810 } attacker=271056 defender=248599 } }
	registerKeyword("active_wars", [this](std::istream& theStream) {
		warsParser.parseStream(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	warsParser.registerRegex(commonItems::integerRegex, [this](const std::string& unused, std::istream& theStream) {
		const War war(theStream); // "none" is a scalar and yields nothing.
		belligerents.insert(war.getAttackers().begin(), war.getAttackers().end());
		belligerents.insert(war.getDefenders().begin(), war.getDefenders().end());
		if (!war.getAttackers().empty() && !war.getDefenders().empty())
			wars.emplace_back(war);
	});
	warsParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void CK3::MilitaryManager::registerRelationKeys()
{
	// active_relations={ { first=16963782 second=17025671 alliances={ { allied_through_0=16963782 allied_through_1=17025671 } }
	//   truce_1={ date=1328.4.5 name="..." } } }
	// truce_0 and truce_1 say which of the two holds the truce; EU5's truces bind both, so we take the later one.
	registerKeyword("active_relations", [this](std::istream& theStream) {
		for (const auto& blob: commonItems::blobList(theStream).getBlobs())
		{
			std::stringstream blobStream(blob);
			addRelation(Relation(blobStream));
		}
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void CK3::MilitaryManager::registerOpinionKeys()
{
	// active_opinions={ { owner=56119 target=58891 temporary_opinion={ ... } scripted_relations={ rival={ flags="AA==" } } } }
	// Only the scripted relations matter to us; who owes whom an opinion for a feast is CK3's business.
	registerKeyword("active_opinions", [this](std::istream& theStream) {
		for (const auto& blob: commonItems::blobList(theStream).getBlobs())
		{
			std::stringstream blobStream(blob);
			addOpinion(Opinion(blobStream));
		}
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void CK3::MilitaryManager::addRelation(const Relation& relation)
{
	if (relation.getFirst() == 0 || relation.getSecond() == 0 || relation.getFirst() == relation.getSecond())
		return; // Half a relation, or one with oneself. Neither is anything EU5 can have.
	const std::pair pair{std::min(relation.getFirst(), relation.getSecond()), std::max(relation.getFirst(), relation.getSecond())};
	if (relation.isAllied())
		alliances.emplace(pair);
	if (relation.getTruceEnd())
		truces[pair] = std::max(truces[pair], *relation.getTruceEnd());
}

void CK3::MilitaryManager::addOpinion(const Opinion& opinion)
{
	if (opinion.getOwner() == 0 || opinion.getTarget() == 0 || opinion.getOwner() == opinion.getTarget() || opinion.getRelations().empty())
		return;
	scriptedRelations[{opinion.getOwner(), opinion.getTarget()}].insert(opinion.getRelations().begin(), opinion.getRelations().end());
}

int CK3::MilitaryManager::getRaisedMen(const long long characterID) const
{
	auto men = 0;
	for (const auto& [armyID, unitID]: armyUnits)
	{
		const auto& ownerItr = unitOwners.find(unitID);
		if (ownerItr == unitOwners.end() || ownerItr->second != characterID)
			continue;
		if (const auto& menItr = armyMen.find(armyID); menItr != armyMen.end())
			men += menItr->second;
	}
	return men;
}
