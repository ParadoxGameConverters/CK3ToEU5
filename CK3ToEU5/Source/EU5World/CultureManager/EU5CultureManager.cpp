#include "EU5CultureManager.h"
#include "CharacterManager/CharacterManager.h"
#include "CultureManager/CK3Culture.h"
#include "Log.h"
#include "ReligionManager/CK3Faith.h"
#include "ReligionManager/CK3Religion.h"
#include <ranges>

void EU5::CultureManager::loadMappers(const mappers::CultureMapper& theCultureMapper,
	 const mappers::ReligionMapper& theReligionMapper,
	 const mappers::LanguageMapper& theLanguageMapper,
	 const mappers::HeritageMapper& theHeritageMapper)
{
	cultureMapper = theCultureMapper;
	religionMapper = theReligionMapper;
	languageMapper = theLanguageMapper;
	heritageMapper = theHeritageMapper;
}

void EU5::CultureManager::loadEU5Cultures(const CultureLoader& cultureLoader)
{
	eu5Cultures = cultureLoader.getCultures();
	dialectLanguages = cultureLoader.getDialectLanguages();
}

void EU5::CultureManager::loadNameLists(const CK3::NameListLoader& nameListLoader)
{
	nameLists.clear();
	for (const auto& [name, nameList]: nameListLoader.getNameLists())
		nameLists.emplace(name, nameList);
	nameLocalizations = nameListLoader.getNameLocalizations();
}

std::optional<std::string> EU5::CultureManager::matchReligion(const CK3::Faith& faith)
{
	if (const auto& matchedItr = matchedFaiths.find(faith.getID()); matchedItr != matchedFaiths.end())
		return matchedItr->second;

	auto match = religionMapper.getEU5Religion(faith.getName(), faith.getReligiousHeadName());
	if (!match && !faith.getTemplate().empty() && faith.getTemplate() != faith.getName())
		match = religionMapper.getEU5Religion(faith.getTemplate(), faith.getReligiousHeadName());
	if (!match && faith.getReligion())
		for (const auto& sibling: faith.getReligion()->getFaiths() | std::views::values) // by id: the oldest faiths first
			if (sibling && sibling->getID() != faith.getID())
				if (match = religionMapper.getEU5Religion(sibling->getName(), sibling->getReligiousHeadName()); match)
				{
					Log(LogLevel::Info) << "<> CK3 faith " << faith.getName() << " follows its sibling " << sibling->getName() << " into " << *match << ".";
					break;
				}
	if (!match)
		Log(LogLevel::Warning) << "CK3 faith " << faith.getName() << " has no EU5 religion, nor does anything related to it.";
	matchedFaiths.emplace(faith.getID(), match);
	return match;
}

std::optional<std::string> EU5::CultureManager::matchCulture(const CK3::Culture& culture,
	 const std::string& eu5Religion,
	 const std::set<std::string>& eu5Geography,
	 const std::string& eu5OwnerTag)
{
	if (const auto& match = cultureMapper.cultureMatch(culture.getName(), eu5Religion, eu5Geography, eu5OwnerTag))
		return match;
	if (culture.getTemplate() && *culture.getTemplate() != culture.getName())
		if (const auto& match = cultureMapper.cultureMatch(*culture.getTemplate(), eu5Religion, eu5Geography, eu5OwnerTag))
			return match;
	return createCulture(culture, eu5Religion, eu5Geography, eu5OwnerTag);
}

std::optional<std::string> EU5::CultureManager::findParentCulture(const CK3::Culture& culture,
	 const std::string& eu5Religion,
	 const std::set<std::string>& eu5Geography,
	 const std::string& eu5OwnerTag,
	 const int depth)
{
	if (depth > 10)
		return std::nullopt; // A culture its own grandparent is a broken save.
	for (const auto& parent: culture.getParents())
	{
		if (!parent)
			continue;
		if (const auto& match = cultureMapper.cultureMatch(parent->getName(), eu5Religion, eu5Geography, eu5OwnerTag); match && eu5Cultures.contains(*match))
			return match;
		if (const auto& match = findParentCulture(*parent, eu5Religion, eu5Geography, eu5OwnerTag, depth + 1))
			return match;
	}
	return std::nullopt;
}

std::optional<std::string> EU5::CultureManager::createCulture(const CK3::Culture& culture,
	 const std::string& eu5Religion,
	 const std::set<std::string>& eu5Geography,
	 const std::string& eu5OwnerTag)
{
	if (const auto& createdItr = createdCultures.find(culture.getID()); createdItr != createdCultures.end())
		return createdItr->second;

	NewCulture newCulture;
	const auto& sanitized = CharacterManager::sanitizeKey(culture.getName());
	newCulture.key = "ck3_" + (sanitized.empty() ? std::to_string(culture.getID()) : sanitized);
	if (std::ranges::any_of(newCultures, [&newCulture](const NewCulture& other) {
			 return other.key == newCulture.key;
		 }))
		newCulture.key += "_" + std::to_string(culture.getID());

	const auto& parent = findParentCulture(culture, eu5Religion, eu5Geography, eu5OwnerTag, 0);
	std::optional<CultureParser> parentDefinition;
	if (parent)
		parentDefinition = eu5Cultures.at(*parent);

	newCulture.language = languageMapper.getEU5Language(culture.getLanguage()).value_or("");
	if (newCulture.language.empty() && parentDefinition)
		newCulture.language = parentDefinition->getLanguage();
	newCulture.cultureGroups = heritageMapper.getEU5CultureGroups(culture.getHeritage());
	if (newCulture.cultureGroups.empty() && parentDefinition)
		newCulture.cultureGroups = parentDefinition->getCultureGroups();
	if (newCulture.language.empty() || newCulture.cultureGroups.empty())
	{
		Log(LogLevel::Warning) << "CK3 culture " << culture.getName() << " (" << culture.getLanguage() << ", " << culture.getHeritage()
									  << ") has no EU5 culture, and we can't make one: we know neither its language nor its family.";
		createdCultures.emplace(culture.getID(), std::nullopt);
		return std::nullopt;
	}

	// How its people look: like its parent, or like anyone of its first group.
	if (parentDefinition)
		newCulture.tags = parentDefinition->getTags();
	else
		for (const auto& definition: eu5Cultures | std::views::values)
			if (std::ranges::find(definition.getCultureGroups(), newCulture.cultureGroups.front()) != definition.getCultureGroups().end() &&
				 !definition.getTags().empty())
			{
				newCulture.tags = definition.getTags();
				break;
			}

	newCulture.color = culture.getColor();
	if (!newCulture.color && parentDefinition)
		newCulture.color = parentDefinition->getColor();
	newCulture.names = culture.getLocalizedNames();
	if (newCulture.names.empty())
		newCulture.names.emplace("english", culture.getName());

	makeDialect(culture, newCulture);

	Log(LogLevel::Info) << "<> CK3 culture " << culture.getName() << " becomes " << newCulture.key << " (" << newCulture.language
							  << (parent ? ", like " + *parent : std::string()) << ").";
	createdCultures.emplace(culture.getID(), newCulture.key);
	newCultures.emplace_back(newCulture);
	return newCulture.key;
}

std::map<std::string, std::map<std::string, std::string>> EU5::CultureManager::getLocalizations() const
{
	std::map<std::string, std::map<std::string, std::string>> localizations;
	for (const auto& culture: newCultures)
	{
		localizations.emplace(culture.key, culture.names);
		if (culture.language == culture.key + "_dialect")
			localizations.emplace(culture.language, culture.names); // A dialect is named for its people.
	}

	// EU5 shows a name as it is unless it is a localization key. Those CK3 names that read as written need nothing;
	// GO_dke must become Gödke.
	for (const auto& dialect: newDialects)
		for (const auto& names: {dialect.maleNames, dialect.femaleNames})
			for (const auto& name: names)
				if (const auto& locItr = nameLocalizations.find(name); locItr != nameLocalizations.end())
					if (std::ranges::any_of(locItr->second | std::views::values, [&name](const std::string& text) {
							 return text != name;
						 }))
						localizations.emplace(name, locItr->second);
	return localizations;
}

void EU5::CultureManager::makeDialect(const CK3::Culture& culture, NewCulture& newCulture)
{
	NewDialect dialect;
	for (const auto& listName: culture.getNameLists())
	{
		const auto& listItr = nameLists.find(listName);
		if (listItr == nameLists.end())
			continue;
		for (const auto& name: listItr->second.maleNames)
			if (std::ranges::find(dialect.maleNames, name) == dialect.maleNames.end())
				dialect.maleNames.emplace_back(name);
		for (const auto& name: listItr->second.femaleNames)
			if (std::ranges::find(dialect.femaleNames, name) == dialect.femaleNames.end())
				dialect.femaleNames.emplace_back(name);
	}
	if (dialect.maleNames.empty() || dialect.femaleNames.empty())
		return; // Half a name list would leave half the children nameless. The language's names will do.

	// A dialect of a dialect is not a thing; we go next to the dialect instead.
	dialect.language = newCulture.language;
	if (const auto& languageItr = dialectLanguages.find(newCulture.language); languageItr != dialectLanguages.end())
		dialect.language = languageItr->second;
	dialect.key = newCulture.key + "_dialect";
	newCulture.language = dialect.key;
	newDialects.emplace_back(dialect);
}
