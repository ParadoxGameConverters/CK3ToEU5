#include "CK3Rite.h"
#include "CK3Faith.h"
#include "CK3Text.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

namespace
{
constexpr long long noneID = 4294967295;
}

CK3::Rite::Rite(std::istream& theStream, const long long theID, const commonItems::Color::Factory& colorFactory): ID(theID)
{
	registerKeys(colorFactory);
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::Rite::registerKeys(const commonItems::Color::Factory& colorFactory)
{
	registerKeyword("rite_type", [this](std::istream& theStream) {
		riteTemplate = commonItems::getString(theStream);
		if (tag.empty())
			tag = riteTemplate; // data.tag comes later and wins, but dynamic rites may not have one.
	});
	registerKeyword("faith", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			faithID = theID;
	});
	registerKeyword("origin_rite", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			originRiteID = theID;
	});
	registerKeyword("head_of_rite", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			headOfRiteID = theID;
	});
	registerKeyword("data", [this](std::istream& theStream) {
		// data={ tag name color tenet doctrine } is the rite's own definition. Its keys don't clash with ours, so the same parser reads it.
		parseStream(theStream);
	});
	registerKeyword("tag", [this](std::istream& theStream) {
		tag = commonItems::getString(theStream);
	});
	registerKeyword("name", [this](std::istream& theStream) {
		customName = cleanUpText(commonItems::getString(theStream));
	});
	registerKeyword("adjective", [this](std::istream& theStream) {
		customAdjective = cleanUpText(commonItems::getString(theStream));
	});
	registerKeyword("adherent", [this](std::istream& theStream) {
		adherent = cleanUpText(commonItems::getString(theStream));
	});
	registerKeyword("adherent_plural", [this](std::istream& theStream) {
		adherentPlural = cleanUpText(commonItems::getString(theStream));
	});
	registerKeyword("desc", [this](std::istream& theStream) {
		description = cleanUpText(commonItems::getString(theStream));
	});
	registerKeyword("icon", [this](std::istream& theStream) {
		icon = commonItems::getString(theStream);
	});
	registerKeyword("color", [this, &colorFactory](std::istream& theStream) {
		try
		{
			color = colorFactory.getColor(theStream);
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << "Rite " << ID << " has a broken color (" << e.what() << "). Leaving it colorless.";
		}
	});
	registerKeyword("tenet", [this](std::istream& theStream) {
		doctrines.emplace_back(commonItems::getString(theStream));
	});
	registerKeyword("doctrine", [this](std::istream& theStream) {
		doctrines.emplace_back(commonItems::getString(theStream));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::shared_ptr<CK3::Religion> CK3::Rite::getReligion() const
{
	if (!faith)
		return nullptr;
	return faith->getReligion();
}
