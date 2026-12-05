#include "MilitaryManager.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <algorithm>
#include <ranges>
#include <sstream>

namespace
{
// Reads one block's scalar fields we care about, ignoring the rest. "none" entries end up with nothing set.
struct Fields
{
	std::optional<long long> owner;
	std::optional<long long> army;
	std::optional<long long> unit;
	std::optional<long long> character;
	std::optional<int> current;
};

Fields readFields(std::istream& theStream)
{
	Fields fields;
	commonItems::parser cachedParser;
	cachedParser.registerKeyword("current", [&fields](std::istream& stream) {
		fields.current = commonItems::getInt(stream);
	});
	cachedParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	commonItems::parser fieldParser;
	fieldParser.registerKeyword("owner", [&fields](std::istream& stream) {
		fields.owner = commonItems::getLlong(stream);
	});
	fieldParser.registerKeyword("army", [&fields](std::istream& stream) {
		fields.army = commonItems::getLlong(stream);
	});
	fieldParser.registerKeyword("unit", [&fields](std::istream& stream) {
		fields.unit = commonItems::getLlong(stream);
	});
	fieldParser.registerKeyword("character", [&fields](std::istream& stream) {
		fields.character = commonItems::getLlong(stream);
	});
	fieldParser.registerKeyword("cached", [&cachedParser](std::istream& stream) {
		cachedParser.parseStream(stream);
	});
	fieldParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
	fieldParser.parseStream(theStream);
	return fields;
}

// One of active_relations: the two characters, whether they're allied, and when the later of their truces ends. truce_0 and truce_1
// say which of the two holds it; EU5's truces bind both, so we don't care.
struct Relation
{
	long long first = 0;
	long long second = 0;
	bool allied = false;
	std::optional<date> truceEnd;
};

Relation readRelation(std::istream& theStream)
{
	Relation relation;
	commonItems::parser truceParser;
	truceParser.registerKeyword("date", [&relation](std::istream& stream) {
		if (const date end(commonItems::getString(stream)); !relation.truceEnd || end > *relation.truceEnd)
			relation.truceEnd = end;
	});
	truceParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	commonItems::parser relationParser;
	relationParser.registerKeyword("first", [&relation](std::istream& stream) {
		relation.first = commonItems::getLlong(stream);
	});
	relationParser.registerKeyword("second", [&relation](std::istream& stream) {
		relation.second = commonItems::getLlong(stream);
	});
	relationParser.registerKeyword("alliances", [&relation](std::istream& stream) {
		relation.allied = !commonItems::blobList(stream).getBlobs().empty();
	});
	relationParser.registerRegex(R"(truce_\d+)", [&truceParser](const std::string& unused, std::istream& stream) {
		truceParser.parseStream(stream);
	});
	relationParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
	relationParser.parseStream(theStream);
	return relation;
}

// One of active_opinions: who feels, about whom, and the scripted relations (rival, friend, grudge...) between them.
struct Opinion
{
	long long owner = 0;
	long long target = 0;
	std::set<std::string> relations;
};

Opinion readOpinion(std::istream& theStream)
{
	Opinion opinion;
	commonItems::parser relationsParser;
	relationsParser.registerRegex(commonItems::catchallRegex, [&opinion](const std::string& relation, std::istream& stream) {
		opinion.relations.emplace(relation);
		commonItems::ignoreItem(relation, stream);
	});

	commonItems::parser opinionParser;
	opinionParser.registerKeyword("owner", [&opinion](std::istream& stream) {
		opinion.owner = commonItems::getLlong(stream);
	});
	opinionParser.registerKeyword("target", [&opinion](std::istream& stream) {
		opinion.target = commonItems::getLlong(stream);
	});
	opinionParser.registerKeyword("scripted_relations", [&relationsParser](std::istream& stream) {
		relationsParser.parseStream(stream);
	});
	opinionParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
	opinionParser.parseStream(theStream);
	return opinion;
}
} // namespace

void CK3::MilitaryManager::loadUnits(std::istream& theStream)
{
	commonItems::parser unitsParser;
	unitsParser.registerRegex(commonItems::integerRegex, [this](const std::string& unitID, std::istream& stream) {
		if (const auto& fields = readFields(stream); fields.owner)
			unitOwners.emplace(std::stoll(unitID), *fields.owner);
	});
	unitsParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
	unitsParser.parseStream(theStream);
	Log(LogLevel::Info) << "<> " << unitOwners.size() << " units on the map.";
}

void CK3::MilitaryManager::loadArmies(std::istream& theStream)
{
	commonItems::parser regimentsParser;
	regimentsParser.registerRegex(commonItems::integerRegex, [this](const std::string& unused, std::istream& stream) {
		if (const auto& fields = readFields(stream); fields.army && fields.current && *fields.current > 0)
			armyMen[*fields.army] += *fields.current;
	});
	regimentsParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	commonItems::parser armiesParser;
	armiesParser.registerRegex(commonItems::integerRegex, [this](const std::string& armyID, std::istream& stream) {
		if (const auto& fields = readFields(stream); fields.unit)
			armyUnits.emplace(std::stoll(armyID), *fields.unit);
	});
	armiesParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	commonItems::parser sectionParser;
	sectionParser.registerKeyword("army_regiments", [&regimentsParser](std::istream& stream) {
		regimentsParser.parseStream(stream);
	});
	sectionParser.registerKeyword("armies", [&armiesParser](std::istream& stream) {
		armiesParser.parseStream(stream);
	});
	sectionParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
	sectionParser.parseStream(theStream);
	Log(LogLevel::Info) << "<> " << armyUnits.size() << " armies raised.";
}

void CK3::MilitaryManager::loadWars(std::istream& theStream)
{
	// 1929379842={ attacker={ participants={ { character=271056 } { character=134282902 } } } defender={ ... } start_date=1325.5.1
	//   casus_belli={ type=individual_county_de_jure_cb targeted_titles={ 17810 } attacker=271056 defender=248599 } }
	War war;
	std::vector<long long>* side = nullptr;
	commonItems::parser sideParser;
	sideParser.registerKeyword("participants", [this, &side](std::istream& stream) {
		for (const auto& blob: commonItems::blobList(stream).getBlobs())
		{
			std::stringstream blobStream(blob);
			if (const auto& fields = readFields(blobStream); fields.character)
			{
				belligerents.emplace(*fields.character);
				if (std::ranges::find(*side, *fields.character) == side->end())
					side->emplace_back(*fields.character);
			}
		}
	});
	sideParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	commonItems::parser casusBelliParser;
	casusBelliParser.registerKeyword("type", [&war](std::istream& stream) {
		war.casusBelli = commonItems::getString(stream);
	});
	casusBelliParser.registerKeyword("targeted_titles", [&war](std::istream& stream) {
		war.targetedTitles = commonItems::getLlongs(stream);
	});
	casusBelliParser.registerKeyword("attacker", [&war](std::istream& stream) {
		war.attacker = commonItems::getLlong(stream);
	});
	casusBelliParser.registerKeyword("defender", [&war](std::istream& stream) {
		war.defender = commonItems::getLlong(stream);
	});
	casusBelliParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	commonItems::parser warParser;
	warParser.registerKeyword("attacker", [&war, &side, &sideParser](std::istream& stream) {
		side = &war.attackers;
		sideParser.parseStream(stream);
	});
	warParser.registerKeyword("defender", [&war, &side, &sideParser](std::istream& stream) {
		side = &war.defenders;
		sideParser.parseStream(stream);
	});
	warParser.registerKeyword("start_date", [&war](std::istream& stream) {
		war.startDate = date(commonItems::getString(stream));
	});
	warParser.registerKeyword("casus_belli", [&casusBelliParser](std::istream& stream) {
		casusBelliParser.parseStream(stream);
	});
	warParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	commonItems::parser activeWarsParser;
	activeWarsParser.registerRegex(commonItems::integerRegex, [this, &war, &warParser](const std::string& unused, std::istream& stream) {
		war = War();
		warParser.parseStream(stream); // "none" is a scalar and yields nothing.
		if (!war.attackers.empty() && !war.defenders.empty())
			wars.emplace_back(war);
	});
	activeWarsParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	commonItems::parser sectionParser;
	sectionParser.registerKeyword("active_wars", [&activeWarsParser](std::istream& stream) {
		activeWarsParser.parseStream(stream);
	});
	sectionParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
	sectionParser.parseStream(theStream);
	Log(LogLevel::Info) << "<> " << wars.size() << " wars, " << belligerents.size() << " characters fighting in them.";
}

void CK3::MilitaryManager::loadRelations(std::istream& theStream)
{
	// active_relations={ { first=16963782 second=17025671 alliances={ { allied_through_0=16963782 allied_through_1=17025671 } }
	//   truce_1={ date=1328.4.5 name="..." } } }
	commonItems::parser sectionParser;
	sectionParser.registerKeyword("active_relations", [this](std::istream& stream) {
		for (const auto& blob: commonItems::blobList(stream).getBlobs())
		{
			std::stringstream blobStream(blob);
			const auto& relation = readRelation(blobStream);
			if (relation.first == 0 || relation.second == 0 || relation.first == relation.second)
				continue; // Half a relation, or one with oneself. Neither is anything EU5 can have.
			const auto pair = std::minmax(relation.first, relation.second);
			if (relation.allied)
				alliances.emplace(pair);
			if (relation.truceEnd)
				truces[pair] = std::max(truces[pair], *relation.truceEnd);
		}
	});
	sectionParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
	sectionParser.parseStream(theStream);
	Log(LogLevel::Info) << "<> " << alliances.size() << " alliances and " << truces.size() << " truces between characters.";
}

void CK3::MilitaryManager::loadOpinions(std::istream& theStream)
{
	// active_opinions={ { owner=56119 target=58891 temporary_opinion={ ... } scripted_relations={ rival={ flags="AA==" } } } }
	// Only the scripted relations matter to us; who owes whom an opinion for a feast is CK3's business.
	commonItems::parser sectionParser;
	sectionParser.registerKeyword("active_opinions", [this](std::istream& stream) {
		for (const auto& blob: commonItems::blobList(stream).getBlobs())
		{
			std::stringstream blobStream(blob);
			const auto& opinion = readOpinion(blobStream);
			if (opinion.owner == 0 || opinion.target == 0 || opinion.owner == opinion.target || opinion.relations.empty())
				continue;
			scriptedRelations[{opinion.owner, opinion.target}].insert(opinion.relations.begin(), opinion.relations.end());
		}
	});
	sectionParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
	sectionParser.parseStream(theStream);
	Log(LogLevel::Info) << "<> " << scriptedRelations.size() << " characters feel strongly about someone.";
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
