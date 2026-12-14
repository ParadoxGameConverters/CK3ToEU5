#include "TitleTagMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <cctype>

void mappers::TitleTagMapper::loadMappingRules(const std::filesystem::path& filePath)
{
	Log(LogLevel::Info) << "-> Parsing title tag mapping rules.";
	registerKeys();
	parseFile(filePath);
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << mappings.size() << " rules loaded.";
}

void mappers::TitleTagMapper::loadMappingRules(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::TitleTagMapper::registerKeys()
{
	registerKeyword("link", [this](std::istream& theStream) {
		const TitleTagMapping theMapping(theStream);
		if (theMapping.getEU5Tag().empty())
		{
			Log(LogLevel::Warning) << "Title-tag mapping for " << theMapping.getCK3Title() << " has no EU5 tag. Skipping.";
			return;
		}
		mappings.emplace_back(theMapping);
	});
	// Anything else up here is a typo, like a comment that lost its #. ignoreItem would eat the next "link", leave its "= { ... }"
	// to the parser, and the parser would stop the whole file at that "}". So a stray word goes alone, and only key = value is skipped.
	registerRegex(commonItems::catchallRegex, [](const std::string& token, std::istream& theStream) {
		Log(LogLevel::Warning) << "Tag mappings: ignoring stray " << token << " outside a link. A comment missing its #?";
		while (std::isspace(theStream.peek()))
			theStream.get();
		if (theStream.peek() == '=')
			commonItems::ignoreItem(token, theStream);
	});
}

void mappers::TitleTagMapper::registerTitle(const std::string& ck3Title, const std::string& eu5Tag)
{
	registeredTitleTags.emplace(ck3Title, eu5Tag);
	usedTags.insert(eu5Tag);
}

std::optional<std::string> mappers::TitleTagMapper::getTagForTitle(const std::string& ck3Title, const std::string& eu5Capital, const std::string& name)
{
	if (ck3Title.empty())
		return std::nullopt;

	// A title that has a tag already keeps it.
	if (const auto& registerItr = registeredTitleTags.find(ck3Title); registerItr != registeredTitleTags.end())
		return registerItr->second;

	// Attempt a capital match.
	if (!eu5Capital.empty())
		for (const auto& mapping: mappings)
			if (const auto& match = mapping.capitalMatch(eu5Capital); match && !usedTags.contains(*match))
			{
				registerTitle(ck3Title, *match);
				return *match;
			}

	// Attempt a title match.
	for (const auto& mapping: mappings)
		if (const auto& match = mapping.titleMatch(ck3Title); match && !usedTags.contains(*match))
		{
			registerTitle(ck3Title, *match);
			return *match;
		}

	// Attempt a name match.
	if (const auto& nameItr = tagNames.find(name); !name.empty() && nameItr != tagNames.end() && !usedTags.contains(nameItr->second))
	{
		registerTitle(ck3Title, nameItr->second);
		return nameItr->second;
	}

	// Generate a new tag.
	const auto generatedTag = generateNewTag();
	registerTitle(ck3Title, generatedTag);
	return generatedTag;
}

std::string mappers::TitleTagMapper::generateNewTag()
{
	// Z00 to Z0Z, then Z10 ... Z9Z, then Y00 and so on down the alphabet. That's 360 tags per letter, and EU5 has no tags with
	// digits in them today, but a mod might, so we check everything we hand out against the reserved list.
	while (true)
	{
		const std::string tag{generatedTagPrefix, generatedTagMidfix, generatedTagSuffix};

		++generatedTagSuffix;
		if (generatedTagSuffix == ':') // :, 1 past 9
			generatedTagSuffix = 'A';	 // jump to A, go on to Z.
		if (generatedTagSuffix == '[') // [, 1 past Z
		{
			generatedTagSuffix = '0';
			++generatedTagMidfix;
			if (generatedTagMidfix == ':')
			{
				generatedTagMidfix = '0';
				--generatedTagPrefix;
				if (generatedTagPrefix < 'A')
					throw std::runtime_error("TitleTagMapper ran out of generated tags. That's 9000+ countries, what did you do?");
			}
		}

		if (!reservedTags.contains(tag) && !usedTags.contains(tag))
			return tag;
	}
}
