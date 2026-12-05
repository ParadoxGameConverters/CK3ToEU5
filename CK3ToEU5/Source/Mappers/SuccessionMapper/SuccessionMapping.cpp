#include "SuccessionMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::SuccessionMapping::SuccessionMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::SuccessionMapping::registerKeys()
{
	registerKeyword("eu5", [this](std::istream& theStream) {
		eu5HeirSelection = commonItems::getString(theStream);
	});
	registerKeyword("ck3", [this](std::istream& theStream) {
		ck3SuccessionLaws.insert(commonItems::getString(theStream));
	});
	registerKeyword("gender", [this](std::istream& theStream) {
		ck3GenderLaws.insert(commonItems::getString(theStream));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<std::string> mappers::SuccessionMapping::match(const std::string& ck3SuccessionLaw, const std::string& ck3GenderLaw) const
{
	if (eu5HeirSelection.empty() || !ck3SuccessionLaws.contains(ck3SuccessionLaw))
		return std::nullopt;
	if (!ck3GenderLaws.empty() && !ck3GenderLaws.contains(ck3GenderLaw))
		return std::nullopt;
	return eu5HeirSelection;
}
