#include "LandedTitle.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

CK3::LandedTitle::LandedTitle(std::istream& theStream, std::string theName, const commonItems::Color::Factory& colorFactory): name(std::move(theName))
{
	registerKeys(colorFactory);
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::LandedTitle::registerKeys(const commonItems::Color::Factory& colorFactory)
{
	registerRegex(R"((h|e|k|d|c|b)_[A-Za-z0-9_\-\']+)", [this, &colorFactory](const std::string& titleName, std::istream& theStream) {
		// A bit of recursion is good for the soul.
		const auto newTitle = std::make_shared<LandedTitle>(theStream, titleName, colorFactory);
		if (newTitle->foundScalar())
			return; // Not a title but a stray value. Mods.
		newTitle->setDeJureLiege(name);
		deJureVassals.emplace_back(titleName);
		nestedTitles.emplace_back(newTitle);
	});
	registerKeyword("color", [this, &colorFactory](std::istream& theStream) {
		try
		{
			color = colorFactory.getColor(theStream);
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << "Landed title " << name << " has a broken color (" << e.what() << "). Painting it grey.";
			color = commonItems::Color(std::array{100, 100, 100});
		}
	});
	registerKeyword("capital", [this](std::istream& theStream) {
		capital = commonItems::getString(theStream);
	});
	registerKeyword("province", [this](std::istream& theStream) {
		provinceID = commonItems::getInt(theStream);
	});
	registerKeyword("definite_form", [this](std::istream& theStream) {
		definiteForm = commonItems::getString(theStream) == "yes";
	});
	registerKeyword("landless", [this](std::istream& theStream) {
		landless = commonItems::getString(theStream) == "yes";
	});
	registerKeyword("can_be_named_after_dynasty", [this](std::istream& theStream) {
		mayBeNamedAfterDynasty = commonItems::getString(theStream) == "yes";
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
