#include "GovernmentTypeLoader.h"
#include "CommonRegexes.h"
#include "GovernmentType.h"
#include "Log.h"
#include "ParserHelpers.h"

void EU5::GovernmentTypeLoader::loadGovernmentTypes(const commonItems::ModFilesystem& modFS)
{
	registerKeys();
	for (const auto& file: modFS.GetAllFilesInFolder("in_game/common/government_types"))
	{
		if (file.extension() != ".txt")
			continue;
		parseFile(file);
	}
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << governmentTypes.size() << " government types loaded.";
}

void EU5::GovernmentTypeLoader::loadGovernmentTypes(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void EU5::GovernmentTypeLoader::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& governmentType, std::istream& theStream) {
		governmentTypes[governmentType] = GovernmentType(theStream).getHeirSelections();
	});
}

bool EU5::GovernmentTypeLoader::mayHaveHeirSelection(const std::string& governmentType, const std::string& heirSelection) const
{
	const auto& typeItr = governmentTypes.find(governmentType);
	return typeItr == governmentTypes.end() || typeItr->second.empty() || typeItr->second.contains(heirSelection);
}
