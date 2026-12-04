#include "CK3Emblem.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

namespace
{
commonItems::Color readCoatColor(std::istream& theStream, const commonItems::Color::Factory& colorFactory)
{
	try
	{
		return colorFactory.getColor(theStream);
	}
	catch (const std::exception& e)
	{
		Log(LogLevel::Warning) << "Emblem color broken (" << e.what() << "), sidestepping with black.";
		return commonItems::Color(std::array{0, 0, 0});
	}
}
} // namespace

CK3::Emblem::Emblem(std::istream& theStream, const commonItems::Color::Factory& colorFactory)
{
	registerKeys(colorFactory);
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::Emblem::registerKeys(const commonItems::Color::Factory& colorFactory)
{
	registerKeyword("texture", [this](std::istream& theStream) {
		texture = commonItems::getString(theStream);
	});
	registerKeyword("color1", [this, &colorFactory](std::istream& theStream) {
		color1 = readCoatColor(theStream, colorFactory);
	});
	registerKeyword("color2", [this, &colorFactory](std::istream& theStream) {
		color2 = readCoatColor(theStream, colorFactory);
	});
	registerKeyword("color3", [this, &colorFactory](std::istream& theStream) {
		color3 = readCoatColor(theStream, colorFactory);
	});
	registerKeyword("mask", [this](std::istream& theStream) {
		mask = commonItems::getInts(theStream);
	});
	registerKeyword("instance", [this](std::istream& theStream) {
		auto instance = EmblemInstance(theStream);
		if (instance.getPosition().empty())
			instance.defaultPosition();
		instances.emplace_back(instance);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
