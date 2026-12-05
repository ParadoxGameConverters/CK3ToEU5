#include "RelationMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include "RelationMapping.h"

void mappers::RelationMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing relation mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << relations.size() << " relations loaded.";
}

void mappers::RelationMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::RelationMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const RelationMapping theMapping(theStream);
		if (theMapping.getEU5Relation().empty())
		{
			Log(LogLevel::Warning) << "A relation link names no eu5 relation. Skipping it.";
			return;
		}
		for (const auto& ck3Relation: theMapping.getCK3Relations())
			if (!relations.emplace(ck3Relation, EU5Relation{theMapping.getEU5Relation(), theMapping.isOneWay()}).second)
				Log(LogLevel::Warning) << "CK3 relation " << ck3Relation << " is mapped twice in relation_map.txt, keeping the first one.";
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<mappers::EU5Relation> mappers::RelationMapper::getEU5Relation(const std::string& ck3Relation) const
{
	if (const auto& relationItr = relations.find(ck3Relation); relationItr != relations.end())
		return relationItr->second;
	return std::nullopt;
}
