#include "TitleTagMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::TitleTagMapping::TitleTagMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::TitleTagMapping::registerKeys()
{
	registerKeyword("eu5", [this](std::istream& theStream) {
		eu5Tag = commonItems::getString(theStream);
	});
	registerKeyword("ck3", [this](std::istream& theStream) {
		ck3Title = commonItems::getString(theStream);
	});
	registerKeyword("capitals", [this](std::istream& theStream) {
		for (const auto& capital: commonItems::getStrings(theStream))
			capitals.insert(capital);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::TitleTagMapping::titleMatch(const std::string& incTitle) const
{
	if (ck3Title.empty() || eu5Tag.empty() || incTitle != ck3Title)
		return std::nullopt;
	return eu5Tag;
}

std::optional<std::string> mappers::TitleTagMapping::capitalMatch(const std::string& eu5Capital) const
{
	if (eu5Capital.empty() || eu5Tag.empty() || !capitals.contains(eu5Capital))
		return std::nullopt;
	return eu5Tag;
}
