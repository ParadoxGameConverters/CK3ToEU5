#include "DiplomacyManager.h"
#include "CharacterManager/CK3Character.h"
#include "CountryManager/EU5Country.h"
#include "Log.h"
#include "TitleManager/Title.h"
#include <ranges>

std::map<std::string, std::string> EU5::DiplomacyManager::getTitleTags(const std::map<std::string, std::shared_ptr<Country>>& countries)
{
	std::map<std::string, std::string> titleTags;
	for (const auto& [tag, country]: countries)
		if (country->getSourceTitle())
			titleTags.emplace(country->getSourceTitle()->getName(), tag);
	return titleTags;
}

bool EU5::DiplomacyManager::canBecomeSubject(const std::string& subject, const std::string& overlord, const std::map<std::string, std::string>& overlords)
{
	if (subject.empty() || overlord.empty() || subject == overlord || overlords.contains(subject))
		return false;
	std::set<std::string> seen;
	for (auto above = overlord; overlords.contains(above) && !seen.contains(above); above = overlords.at(above))
	{
		seen.emplace(above);
		if (overlords.at(above) == subject)
			return false;
	}
	return true;
}

void EU5::DiplomacyManager::importSubjects(const std::map<std::string, std::shared_ptr<Country>>& countries, const date& startDate)
{
	Log(LogLevel::Info) << "-> Sorting out who answers to whom.";
	const auto& titleTags = getTitleTags(countries);
	const auto findTag = [&titleTags](const std::shared_ptr<CK3::Title>& title) -> std::string {
		if (!title)
			return {};
		const auto& tagItr = titleTags.find(title->getName());
		return tagItr == titleTags.end() ? std::string() : tagItr->second;
	};

	auto vassals = 0;
	for (const auto& [tag, country]: countries)
	{
		const auto& title = country->getSourceTitle();
		if (!title || !title->getGeneratedLiege())
			continue;
		const auto& overlord = findTag(title->getGeneratedLiege());
		if (!canBecomeSubject(tag, overlord, overlords))
			continue;
		agreements.emplace_back(Agreement{"dependency", overlord, tag, "vassal", startDate});
		overlords.emplace(tag, overlord);
		++vassals;
	}

	auto tributaries = 0;
	for (const auto& [tag, country]: countries)
	{
		const auto& title = country->getSourceTitle();
		if (!title || !title->getHolder() || !title->getHolder()->getSuzerain())
			continue;
		const auto& overlord = findTag(title->getHolder()->getSuzerain()->getPrimaryTitle());
		if (!canBecomeSubject(tag, overlord, overlords))
			continue;
		agreements.emplace_back(Agreement{"dependency", overlord, tag, "tributary", startDate});
		overlords.emplace(tag, overlord);
		++tributaries;
	}
	Log(LogLevel::Info) << "<> " << vassals << " vassals and " << tributaries << " tributaries.";
}

void EU5::DiplomacyManager::importHRE(const std::shared_ptr<CK3::Title>& hreTitle, const std::map<std::string, std::shared_ptr<Country>>& countries)
{
	if (!hreTitle)
		return;
	Log(LogLevel::Info) << "-> Crowning the Emperor.";

	InternationalOrganization hre;
	hre.type = "hre";
	hre.creationDate = date("962.2.2");
	std::vector<std::string> electors;
	for (const auto& [tag, country]: countries)
	{
		const auto& title = country->getSourceTitle();
		if (!title || (!title->isInHRE() && !title->isHREEmperor()))
			continue;
		hre.members.emplace_back(tag);
		hre.locations.insert(hre.locations.end(), country->getLocations().begin(), country->getLocations().end());
		if (title->isHREEmperor())
			hre.leader = tag;
		if (title->isElectorate())
			electors.emplace_back(tag);
	}
	if (hre.members.empty())
	{
		Log(LogLevel::Info) << "<> " << hreTitle->getName() << " has no members left in EU5. No Empire.";
		return;
	}
	if (hre.leader.empty())
		Log(LogLevel::Warning) << "The Empire has members but no emperor. EU5 will elect one.";
	else
		hre.roles.emplace_back("emperor", std::vector{hre.leader});
	if (!electors.empty())
		hre.roles.emplace_back("elector", electors);
	internationalOrganizations.emplace_back(hre);
	Log(LogLevel::Info) << "<> " << hreTitle->getName() << " is the Empire: " << hre.members.size() << " members, " << electors.size() << " electors, "
							  << (hre.leader.empty() ? std::string("no emperor") : hre.leader + " the emperor") << ".";
}

void EU5::DiplomacyManager::importCatholicChurch(const std::map<std::string, std::shared_ptr<Country>>& countries)
{
	for (const auto& [tag, country]: countries)
	{
		const auto& title = country->getSourceTitle();
		if (!title || !title->isThePope())
			continue;
		if (country->getDetails().religion != "catholic")
		{
			Log(LogLevel::Info) << "<> The pope's " << tag << " is not catholic in EU5. No Church.";
			return;
		}
		InternationalOrganization church;
		church.type = "catholic_church";
		church.creationDate = date("33.1.1");
		church.members = {tag};
		church.leader = tag;
		internationalOrganizations.emplace_back(church);
		Log(LogLevel::Info) << "<> " << tag << " leads the Catholic Church.";
		return;
	}
	Log(LogLevel::Info) << "<> No pope sits in CK3's lands. No Church.";
}

void EU5::DiplomacyManager::importMiddleKingdom(const std::shared_ptr<CK3::Title>& celestialTitle,
	 const std::map<std::string, std::shared_ptr<Country>>& countries)
{
	if (!celestialTitle)
		return;

	std::string emperor;
	for (const auto& [tag, country]: countries)
		if (country->getSourceTitle() && country->getSourceTitle()->getName() == celestialTitle->getName())
			emperor = tag;
	if (emperor.empty() && celestialTitle->getHolder())
		if (const auto& primary = celestialTitle->getHolder()->getPrimaryTitle())
			if (const auto& tagItr = getTitleTags(countries).find(primary->getName()); tagItr != getTitleTags(countries).end())
				emperor = tagItr->second;
	if (emperor.empty())
	{
		Log(LogLevel::Info) << "<> " << celestialTitle->getName() << " made no country. No Middle Kingdom.";
		return;
	}

	InternationalOrganization middleKingdom;
	middleKingdom.type = "middle_kingdom";
	middleKingdom.members = {emperor};
	for (const auto& [subject, overlord]: overlords)
		if (overlord == emperor)
			middleKingdom.members.emplace_back(subject);
	middleKingdom.leader = emperor;
	middleKingdom.regions = {"north_china_region", "south_china_region", "west_china_region"};
	internationalOrganizations.emplace_back(middleKingdom);
	Log(LogLevel::Info) << "<> " << emperor << " holds the Mandate of Heaven, with " << middleKingdom.members.size() - 1 << " subjects in the Middle Kingdom.";
}
