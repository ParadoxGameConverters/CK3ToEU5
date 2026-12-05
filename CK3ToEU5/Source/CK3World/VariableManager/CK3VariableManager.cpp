#include "CK3VariableManager.h"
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
			std::string flag;
			std::string type;
			parser entryParser;
			parser dataParser;
			dataParser.registerKeyword("type", [&type](std::istream& dataStream) {
				type = commonItems::getString(dataStream);
			});
			dataParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
			entryParser.registerKeyword("flag", [&flag](std::istream& entryStream) {
				flag = commonItems::getString(entryStream);
			});
			entryParser.registerKeyword("data", [&dataParser](std::istream& entryStream) {
				dataParser.parseStream(entryStream);
			});
			entryParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
			entryParser.parseStream(blobStream);
			if (!flag.empty())
				variables[flag] = type;
		}
	});
	registerKeyword("list", [this](std::istream& theStream) {
		for (const auto& blob: commonItems::blobList(theStream).getBlobs())
		{
			std::stringstream blobStream(blob);
			std::string name;
			parser entryParser;
			entryParser.registerKeyword("name", [&name](std::istream& entryStream) {
				name = commonItems::getString(entryStream);
			});
			entryParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
			entryParser.parseStream(blobStream);
			if (!name.empty())
				lists.insert(name);
		}
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
