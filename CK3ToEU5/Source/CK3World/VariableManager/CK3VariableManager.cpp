#include "CK3VariableManager.h"
#include "CK3Variable.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

void CK3::VariableManager::loadVariables(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::VariableManager::registerKeys()
{
	registerKeyword("data", [this](std::istream& theStream) {
		for (const auto& blob: commonItems::blobList(theStream).getBlobs())
		{
			std::stringstream blobStream(blob);
			if (const Variable variable(blobStream); !variable.getFlag().empty())
				variables[variable.getFlag()] = variable.getType();
		}
	});
	registerKeyword("list", [this](std::istream& theStream) {
		for (const auto& blob: commonItems::blobList(theStream).getBlobs())
		{
			std::stringstream blobStream(blob);
			if (const Variable variable(blobStream); !variable.getName().empty())
				lists.insert(variable.getName());
		}
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
