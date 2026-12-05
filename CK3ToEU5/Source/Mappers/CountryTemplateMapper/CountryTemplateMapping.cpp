#include "CountryTemplateMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"
#include <algorithm>

mappers::CountryTemplateMapping::CountryTemplateMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::CountryTemplateMapping::registerKeys()
{
	registerKeyword("template", [this](std::istream& theStream) {
		countryTemplate = commonItems::getString(theStream);
	});
	registerKeyword("government", [this](std::istream& theStream) {
		governments.insert(commonItems::getString(theStream));
	});
	registerKeyword("religion", [this](std::istream& theStream) {
		religions.insert(commonItems::getString(theStream));
	});
	registerKeyword("religion_group", [this](std::istream& theStream) {
		religionGroups.insert(commonItems::getString(theStream));
	});
	registerKeyword("geography", [this](std::istream& theStream) {
		geography.insert(commonItems::getString(theStream));
	});
	registerKeyword("coastal", [this](std::istream& theStream) {
		coastal = commonItems::getString(theStream) == "yes";
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

bool mappers::CountryTemplateMapping::matches(const CountryProfile& profile) const
{
	if (!governments.empty() && !governments.contains(profile.government))
		return false;
	if (!religions.empty() && !religions.contains(profile.religion))
		return false;
	if (!religionGroups.empty() && !religionGroups.contains(profile.religionGroup))
		return false;
	if (!geography.empty() && std::ranges::none_of(geography, [&profile](const std::string& place) {
			 return profile.geography.contains(place);
		 }))
		return false;
	return !coastal || *coastal == profile.coastal;
}
