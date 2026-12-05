#include "CultureMappingRule.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::CultureMappingRule::CultureMappingRule(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::CultureMappingRule::registerKeys()
{
	registerKeyword("eu5", [this](std::istream& theStream) {
		eu5Culture = commonItems::getString(theStream);
	});
	registerKeyword("ck3", [this](std::istream& theStream) {
		ck3Cultures.insert(commonItems::getString(theStream));
	});
	registerKeyword("religion", [this](std::istream& theStream) {
		religions.insert(commonItems::getString(theStream));
	});
	registerKeyword("region", [this](std::istream& theStream) {
		regions.insert(commonItems::getString(theStream));
	});
	registerKeyword("owner", [this](std::istream& theStream) {
		owners.insert(commonItems::getString(theStream));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem); // tech, gfx and province from CK3ToEU4 rules land here.
}

std::optional<std::string> mappers::CultureMappingRule::cultureMatch(const std::string& ck3Culture,
	 const std::string& eu5Religion,
	 const std::set<std::string>& eu5Geography,
	 const std::string& eu5OwnerTag) const
{
	// We need at least a viable CK3 culture, and somewhere to send it.
	if (ck3Culture.empty() || eu5Culture.empty())
		return std::nullopt;

	if (!ck3Cultures.contains(ck3Culture))
		return std::nullopt;

	if (!owners.empty())
		if (eu5OwnerTag.empty() || !owners.contains(eu5OwnerTag))
			return std::nullopt;

	if (!religions.empty())
		if (eu5Religion.empty() || !religions.contains(eu5Religion))
			return std::nullopt;

	// Asking for a regions check without knowing where we are is pointless. Region names that don't exist in EU5 simply never
	// match, so a rule written for an older map quietly stops working instead of catching everyone.
	if (!regions.empty())
	{
		auto regionMatch = false;
		for (const auto& region: regions)
			if (eu5Geography.contains(region))
				regionMatch = true;
		if (!regionMatch)
			return std::nullopt;
	}

	return eu5Culture;
}

std::optional<std::string> mappers::CultureMappingRule::cultureRegionalMatch(const std::string& ck3Culture,
	 const std::string& eu5Religion,
	 const std::set<std::string>& eu5Geography,
	 const std::string& eu5OwnerTag) const
{
	// This is a regional match. We need a mapping within the given region, so if the
	// mapping rule has no regional qualifiers it needs to fail.
	if (regions.empty())
		return std::nullopt;

	// Otherwise, as usual.
	return cultureMatch(ck3Culture, eu5Religion, eu5Geography, eu5OwnerTag);
}

std::optional<std::string> mappers::CultureMappingRule::cultureNonRegionalNonReligiousMatch(const std::string& ck3Culture,
	 const std::string& eu5Religion,
	 const std::set<std::string>& eu5Geography,
	 const std::string& eu5OwnerTag) const
{
	// This is a non regional non religious match. We need a mapping without any region/religion, so if the
	// mapping rule has any regional/religious qualifiers it needs to fail.
	if (!regions.empty() || !religions.empty())
		return std::nullopt;

	// Otherwise, as usual.
	return cultureMatch(ck3Culture, eu5Religion, eu5Geography, eu5OwnerTag);
}
