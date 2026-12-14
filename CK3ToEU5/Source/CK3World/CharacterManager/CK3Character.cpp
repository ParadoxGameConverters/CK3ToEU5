#include "CK3Character.h"
#include "CommonRegexes.h"
#include "DynastyManager/CK3House.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "TitleManager/Title.h"

namespace
{
constexpr long long noneID = 4294967295;
}

CK3::Character::Character(std::istream& theStream, const long long theID): ID(theID)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	deadParser.clearRegisteredKeywords();
	currencyParser.clearRegisteredKeywords();
	name = nameKey;
}

void CK3::Character::registerKeys()
{
	registerKeyword("first_name", [this](std::istream& theStream) {
		nameKey = commonItems::getString(theStream);
	});
	registerKeyword("nickname", [this](std::istream& theStream) {
		nicknameKey = commonItems::getString(theStream);
	});
	registerKeyword("nickname_text", [this](std::istream& theStream) {
		nicknameText = commonItems::getString(theStream);
	});
	registerKeyword("birth", [this](std::istream& theStream) {
		birthDate = date(commonItems::getString(theStream));
	});
	registerKeyword("female", [this](std::istream& theStream) {
		female = commonItems::getString(theStream) == "yes";
	});
	registerKeyword("regnal_name", [this](std::istream& theStream) {
		regnalNameKey = commonItems::getString(theStream);
	});
	registerKeyword("culture", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			cultureID = theID;
	});
	registerKeyword("rite", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			riteID = theID;
	});
	registerKeyword("dynasty_house", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			houseID = theID;
	});
	registerKeyword("skill", [this](std::istream& theStream) {
		const auto& skillList = commonItems::getInts(theStream);
		if (skillList.size() < 5)
		{
			Log(LogLevel::Warning) << "Character " << ID << " has a malformed skills block! Size: " << skillList.size();
			return;
		}
		skills.diplomacy = skillList[0];
		skills.martial = skillList[1];
		skills.stewardship = skillList[2];
		skills.intrigue = skillList[3];
		skills.learning = skillList[4];
		if (skillList.size() > 5)
			skills.prowess = skillList[5];
	});
	registerKeyword("traits", [this](std::istream& theStream) {
		traitIDs = commonItems::getInts(theStream);
	});
	registerKeyword("dead_data", [this](std::istream& theStream) {
		// The dead keep their old domain in here. We don't want it, just the date.
		dead = true;
		deadParser.parseStream(theStream);
	});
	// These blocks hold nothing that would clash with our keys, so we just walk into them.
	registerRegex("alive_data|court_data|family_data", [this](const std::string& unused, std::istream& theStream) {
		parseStream(theStream);
	});
	registerKeyword("piety", [this](std::istream& theStream) {
		piety = parseCurrency(theStream);
	});
	registerKeyword("prestige", [this](std::istream& theStream) {
		prestige = parseCurrency(theStream);
	});
	registerKeyword("gold", [this](std::istream& theStream) {
		gold = parseCurrency(theStream);
	});
	registerKeyword("obedience_target", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			suzerainID = theID;
	});
	registerKeyword("employer", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			employerID = theID;
	});
	registerKeyword("knight", [this](std::istream& theStream) {
		knight = commonItems::getString(theStream) == "yes";
	});
	registerRegex("council_task|special_council_tasks", [this](const std::string& unused, std::istream& theStream) {
		councilor = true;
		commonItems::ignoreItem(unused, theStream);
	});
	registerKeyword("primary_spouse", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			spouseID = theID;
	});
	registerKeyword("child", [this](std::istream& theStream) {
		childrenIDs = commonItems::getLlongs(theStream);
	});
	registerKeyword("landed_data", [this](std::istream& theStream) {
		domain = std::make_shared<CharacterDomain>(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	deadParser.registerKeyword("date", [this](std::istream& theStream) {
		deathDate = date(commonItems::getString(theStream));
	});
	deadParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);

	// piety={ currency=600 accumulated=1227 } and gold={ value=12.5 }. We want what they have now, not what they ever had.
	currencyParser.registerRegex("currency|value", [this](const std::string& unused, std::istream& theStream) {
		currencyValue = commonItems::getDouble(theStream);
	});
	currencyParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

double CK3::Character::parseCurrency(std::istream& theStream)
{
	currencyValue = 0;
	currencyParser.parseStream(theStream);
	return currencyValue;
}

std::string CK3::Character::getDynastyName() const
{
	if (!house)
		return {};
	return house->getLocalizedName("english");
}

std::string CK3::Character::getGovernment() const
{
	if (!domain)
		return {};
	return domain->getGovernment();
}

std::shared_ptr<CK3::Title> CK3::Character::getPrimaryTitle() const
{
	if (!domain || domain->getDomain().empty())
		return nullptr;
	return domain->getDomain().front();
}

void CK3::Character::dropTitleFromDomain(const long long titleID) const
{
	if (domain)
		domain->dropTitleFromDomain(titleID);
}
