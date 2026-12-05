#include "CharacterDomain.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include "TitleManager/Title.h"

CK3::CharacterDomain::CharacterDomain(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::CharacterDomain::registerKeys()
{
	registerKeyword("government", [this](std::istream& theStream) {
		government = commonItems::getString(theStream);
	});
	registerKeyword("laws", [this](std::istream& theStream) {
		for (const auto& law: commonItems::getStrings(theStream))
			laws.insert(law);
	});
	registerKeyword("vassal_power_value", [this](std::istream& theStream) {
		vassalPowerValue = commonItems::getDouble(theStream);
	});
	registerKeyword("is_powerful_vassal", [this](std::istream& theStream) {
		powerfulVassal = commonItems::getString(theStream) == "yes";
	});
	registerKeyword("realm_capital", [this](std::istream& theStream) {
		realmCapitalID = commonItems::getLlong(theStream);
	});
	registerKeyword("domain", [this](std::istream& theStream) {
		domainIDs = commonItems::getLlongs(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void CK3::CharacterDomain::dropTitleFromDomain(const long long titleID)
{
	std::erase(domainIDs, titleID);
	std::erase_if(domain, [titleID](const std::shared_ptr<Title>& title) {
		return title && title->getID() == titleID;
	});
}
