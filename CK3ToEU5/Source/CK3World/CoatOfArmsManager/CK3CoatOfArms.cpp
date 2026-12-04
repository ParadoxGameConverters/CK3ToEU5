#include "CK3CoatOfArms.h"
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
		Log(LogLevel::Warning) << "Coat of arms color broken (" << e.what() << "), sidestepping with black.";
		return commonItems::Color(std::array{0, 0, 0});
	}
}
} // namespace

CK3::CoatOfArms::CoatOfArms(std::istream& theStream, const long long theID, const commonItems::Color::Factory& colorFactory): ID(theID)
{
	registerKeys(colorFactory);
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::CoatOfArms::registerKeys(const commonItems::Color::Factory& colorFactory)
{
	registerKeyword("pattern", [this](std::istream& theStream) {
		pattern = commonItems::getString(theStream);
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
	registerKeyword("textured_emblem", [this, &colorFactory](std::istream& theStream) {
		texturedEmblems.emplace_back(Emblem(theStream, colorFactory));
	});
	registerKeyword("colored_emblem", [this, &colorFactory](std::istream& theStream) {
		coloredEmblems.emplace_back(Emblem(theStream, colorFactory));
	});
	registerKeyword("sub", [this, &colorFactory](std::istream& theStream) {
		subs.emplace_back(std::make_shared<CoatOfArms>(theStream, 0, colorFactory));
	});
	registerKeyword("instance", [this](std::istream& theStream) {
		auto instance = EmblemInstance(theStream);
		if (instance.getOffset().empty())
			instance.defaultOffset();
		instances.emplace_back(instance);
	});
	registerKeyword("parent", [this](std::istream& theStream) {
		parentName = commonItems::getString(theStream);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
