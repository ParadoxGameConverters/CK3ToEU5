#include "Title.h"
#include "CharacterManager/CK3Character.h"
#include "CommonRegexes.h"
#include "CountyManager/CountyDetail.h"
#include "LandedTitlesLoader/LandedTitle.h"
#include "Log.h"
#include "ParserHelpers.h"
#include <ranges>

namespace
{
constexpr long long noneID = 4294967295;
}

CK3::Title::Title(std::istream& theStream, const long long theID, const commonItems::Color::Factory& colorFactory): ID(theID)
{
	registerKeys(colorFactory);
	registerNameKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
	nameParser.clearRegisteredKeywords();

	// A title without a holder does not, in fact, exist. Whatever liege it claims to have is a leftover.
	if (!holderID)
		dfLiegeID.reset();
}

void CK3::Title::registerKeys(const commonItems::Color::Factory& colorFactory)
{
	registerKeyword("key", [this](std::istream& theStream) {
		name = commonItems::getString(theStream);
	});
	registerKeyword("type", [this](std::istream& theStream) {
		type = commonItems::getString(theStream);
	});
	registerKeyword("title_name_data", [this](std::istream& theStream) {
		nameParser.parseStream(theStream);
	});
	// Older saves had these at top level.
	registerKeyword("name", [this](std::istream& theStream) {
		displayName = cleanUpDisplayName(commonItems::getString(theStream));
	});
	registerKeyword("adj", [this](std::istream& theStream) {
		adjective = cleanUpDisplayName(commonItems::getString(theStream));
	});
	registerKeyword("date", [this](std::istream& theStream) {
		creationDate = date(commonItems::getString(theStream));
	});
	registerKeyword("history_government", [this](std::istream& theStream) {
		historyGovernment = commonItems::getString(theStream);
	});
	registerKeyword("laws", [this](std::istream& theStream) {
		for (const auto& law: commonItems::getStrings(theStream))
			laws.insert(law);
	});
	registerKeyword("capital", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			capitalID = theID;
	});
	registerKeyword("de_facto_liege", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			dfLiegeID = theID;
	});
	registerKeyword("de_jure_liege", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			djLiegeID = theID;
	});
	registerKeyword("de_jure_vassals", [this](std::istream& theStream) {
		djVassalIDs = commonItems::getLlongs(theStream);
	});
	registerKeyword("holder", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			holderID = theID;
	});
	registerKeyword("heir", [this](std::istream& theStream) {
		heirIDs = commonItems::getLlongs(theStream);
	});
	registerKeyword("claim", [this](std::istream& theStream) {
		claimantIDs = commonItems::getLlongs(theStream);
	});
	registerKeyword("succession_election", [this](std::istream& theStream) {
		parser electionParser;
		electionParser.registerKeyword("electors", [this](std::istream& electorStream) {
			electorIDs = commonItems::getLlongs(electorStream);
		});
		electionParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
		electionParser.parseStream(theStream);
	});
	registerKeyword("history", [this](std::istream& theStream) {
		parseHistory(theStream);
	});
	registerKeyword("coat_of_arms_id", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			coatID = theID;
	});
	registerKeyword("confederation", [this](std::istream& theStream) {
		if (const auto theID = commonItems::getLlong(theStream); theID != noneID)
			confederationID = theID;
	});
	registerKeyword("color", [this, &colorFactory](std::istream& theStream) {
		try
		{
			color = colorFactory.getColor(theStream);
		}
		catch (const std::exception& e)
		{
			Log(LogLevel::Warning) << "Title " << ID << " has a color we can't read: " << e.what();
		}
	});
	registerKeyword("landless", [this](std::istream& theStream) {
		landless = commonItems::getString(theStream) == "yes";
	});
	registerKeyword("theocratic_lease", [this](std::istream& theStream) {
		theocraticLease = commonItems::getString(theStream) == "yes";
	});
	registerKeyword("capital_barony", [this](std::istream& theStream) {
		countyCapitalBarony = commonItems::getString(theStream) == "yes";
	});
	registerKeyword("duchy_capital_barony", [this](std::istream& theStream) {
		duchyCapitalBarony = commonItems::getString(theStream) == "yes";
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void CK3::Title::registerNameKeys()
{
	// title_name_data={ name="Roman Empire" article="the " adj="Roman" title_history_names={ { date=1.1.1 name="h_roman_empire" } } }
	nameParser.registerKeyword("name", [this](std::istream& theStream) {
		displayName = cleanUpDisplayName(commonItems::getString(theStream));
	});
	nameParser.registerKeyword("adj", [this](std::istream& theStream) {
		adjective = cleanUpDisplayName(commonItems::getString(theStream));
	});
	nameParser.registerKeyword("specific_title_name", [this](std::istream& theStream) {
		specificName = cleanUpDisplayName(commonItems::getString(theStream));
	});
	nameParser.registerKeyword("article", [this](std::istream& theStream) {
		article = commonItems::getString(theStream);
	});
	nameParser.registerKeyword("title_history_names", [this](std::istream& theStream) {
		// The newest entry is the name the title goes by now.
		date latestDate(-5000, 1, 1);
		for (const auto& blob: commonItems::blobList(theStream).getBlobs())
		{
			std::stringstream blobStream(blob);
			date entryDate;
			std::string entryName;
			parser entryParser;
			entryParser.registerKeyword("date", [&entryDate](std::istream& entryStream) {
				entryDate = date(commonItems::getString(entryStream));
			});
			entryParser.registerKeyword("name", [&entryName](std::istream& entryStream) {
				entryName = commonItems::getString(entryStream);
			});
			entryParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
			entryParser.parseStream(blobStream);
			if (!entryName.empty() && entryDate >= latestDate)
			{
				latestDate = entryDate;
				alteredName = cleanUpDisplayName(entryName);
			}
		}
	});
	nameParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void CK3::Title::parseHistory(std::istream& theStream)
{
	// history={ 800.12.25=10313 814.1.28={ type=destroyed holder=10313 } 1137.12.4={ type=conquest holder=51842 } }
	// A destroyed title names its last holder, but nobody holds it from that day on.
	parser historyParser;
	historyParser.registerRegex(R"(-?\d+\.\d+\.\d+)", [this](const std::string& theDate, std::istream& historyStream) {
		const commonItems::stringOfItem item(historyStream);
		if (item.foundScalar())
		{
			try
			{
				holderHistoryIDs.emplace_back(date(theDate), std::stoll(*item.getScalar()));
			}
			catch (const std::exception&)
			{
				Log(LogLevel::Warning) << "Title " << ID << " has an invalid previous holder: " << *item.getScalar();
			}
			return;
		}
		std::stringstream itemStream(item.getString());
		std::optional<long long> holder;
		auto destroyed = false;
		parser entryParser;
		entryParser.registerKeyword("holder", [&holder](std::istream& entryStream) {
			if (const auto theID = commonItems::getLlong(entryStream); theID != noneID)
				holder = theID;
		});
		entryParser.registerKeyword("type", [&destroyed](std::istream& entryStream) {
			destroyed = commonItems::getString(entryStream) == "destroyed";
		});
		entryParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
		entryParser.parseStream(itemStream);
		if (destroyed)
			holderHistoryIDs.emplace_back(date(theDate), std::nullopt);
		else if (holder)
			holderHistoryIDs.emplace_back(date(theDate), *holder);
	});
	historyParser.registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
	historyParser.parseStream(theStream);
}

std::string CK3::Title::cleanUpDisplayName(const std::string& theName)
{
	// Names can carry \x15 formatting blocks: \x15L...\x15! for links and such. We keep what's outside of them.
	// This is CK3ToEU4's logic, it has handled everything thrown at it so far.
	auto displayName = theName;
	auto start = displayName.find('\x15');
	if (start == std::string::npos)
		return displayName;

	auto silence = false;
	auto silenceOverRide = false;
	auto braceDepth = 0;
	std::string newName;
	while (start != std::string::npos)
	{
		if ((!silence || silenceOverRide) && start != 0)
		{
			newName += displayName.substr(0, start);
			displayName = displayName.substr(start, displayName.length());
			silence = true;
			silenceOverRide = false;
			start = displayName.find('\x15');
		}
		else if (start + 1 < displayName.length() && displayName.at(start + 1) == 'L')
		{
			if (displayName.length() >= start + 3)
				displayName = displayName.substr(start + 3, displayName.length());
			else
				break;
			silence = true;
			silenceOverRide = true;
			braceDepth++;
			start = displayName.find('\x15');
		}
		else if (start + 1 < displayName.length() && displayName.at(start + 1) == '!')
		{
			displayName = displayName.substr(start + 2, displayName.length());
			braceDepth--;
			if (braceDepth <= 0)
			{
				silence = false;
				braceDepth = 0;
			}
			silenceOverRide = false;
			start = displayName.find('\x15');
		}
		else
		{
			silence = true;
			silenceOverRide = false;
			displayName = displayName.substr(start + 1, displayName.length());
			braceDepth++;
			start = displayName.find('\x15');
		}
	}
	// Whatever trails the last block is ours too. CK3ToEU4 dropped it.
	if (!silence)
		newName += displayName;
	return newName;
}

std::optional<std::string> CK3::Title::getAlteredName() const
{
	if (alteredName.empty() || alteredName == name)
		return std::nullopt;
	return alteredName;
}

CK3::LEVEL CK3::Title::getLevel() const
{
	return getLevel(0);
}

CK3::LEVEL CK3::Title::getLevel(const int depth) const
{
	if (name.starts_with("b_"))
		return LEVEL::BARONY;
	if (name.starts_with("c_"))
		return LEVEL::COUNTY;
	if (name.starts_with("d_"))
		return LEVEL::DUCHY;
	if (name.starts_with("k_"))
		return LEVEL::KINGDOM;
	if (name.starts_with("e_"))
		return LEVEL::EMPIRE;
	if (name.starts_with("h_"))
		return LEVEL::HEGEMONY;
	if (dynamicLevel)
		return *dynamicLevel;
	// Dynamic titles without a template tier. A step above our highest de jure vassal, or a step below our de jure liege.
	// CK3ToEU4 capped this the wrong way round (max instead of min) and made everyone with vassals an empire.
	if (depth > 10)
		return LEVEL::EMPIRE;
	auto level = -1;
	for (const auto& vassal: djVassals | std::views::values)
	{
		if (!vassal)
			continue;
		const auto vassalLevel = static_cast<int>(vassal->getLevel(depth + 1));
		level = std::max(level, vassalLevel + 1);
	}
	if (level > -1)
		return static_cast<LEVEL>(std::min(level, static_cast<int>(LEVEL::HEGEMONY)));
	if (djLiege)
		return static_cast<LEVEL>(std::max(static_cast<int>(djLiege->getLevel(depth + 1)) - 1, 0));
	// Landless mercenaries and such. Wrong for them perhaps, but they hold no land so it doesn't matter.
	return LEVEL::EMPIRE;
}

bool CK3::Title::isLandless() const
{
	return landless || (landedTitle && landedTitle->isLandless());
}

std::optional<commonItems::Color> CK3::Title::getColor() const
{
	if (color)
		return color;
	if (landedTitle && landedTitle->getColor())
		return landedTitle->getColor();
	return std::nullopt;
}

std::string CK3::Title::getHolderGovernment() const
{
	if (!holder)
		return {};
	return holder->getGovernment();
}

std::set<int> CK3::Title::getProvinceIDs() const
{
	std::set<int> provinceIDs;
	if (getLevel() == LEVEL::BARONY)
	{
		if (landedTitle && landedTitle->getProvinceID())
			provinceIDs.insert(*landedTitle->getProvinceID());
		return provinceIDs;
	}
	if (getLevel() == LEVEL::COUNTY)
		for (const auto& barony: djVassals | std::views::values)
			if (barony && barony->getLandedTitle() && barony->getLandedTitle()->getProvinceID())
				provinceIDs.insert(*barony->getLandedTitle()->getProvinceID());
	return provinceIDs;
}

std::string CK3::Title::getLocalizedName(const std::string& language) const
{
	if (const auto& nameItr = localizedNames.find(language); nameItr != localizedNames.end())
		return nameItr->second;
	if (const auto& nameItr = localizedNames.find("english"); nameItr != localizedNames.end())
		return nameItr->second;
	if (!displayName.empty())
		return displayName;
	return name;
}

std::string CK3::Title::getLocalizedAdjective(const std::string& language) const
{
	if (const auto& adjItr = localizedAdjectives.find(language); adjItr != localizedAdjectives.end())
		return adjItr->second;
	if (const auto& adjItr = localizedAdjectives.find("english"); adjItr != localizedAdjectives.end())
		return adjItr->second;
	return adjective;
}

void CK3::Title::setDFLiege(const std::shared_ptr<Title>& theLiege)
{
	dfLiege = theLiege;
	if (theLiege)
		dfLiegeID = theLiege->getID();
}

void CK3::Title::setDJLiege(const std::shared_ptr<Title>& theLiege)
{
	djLiege = theLiege;
	if (theLiege)
		djLiegeID = theLiege->getID();
}

void CK3::Title::setHolder(const std::shared_ptr<Character>& theHolder)
{
	holder = theHolder;
	if (theHolder)
		holderID = theHolder->getID();
}

void CK3::Title::resetDFLiege()
{
	dfLiege.reset();
	dfLiegeID.reset();
}

void CK3::Title::resetDJLiege()
{
	djLiege.reset();
	djLiegeID.reset();
}

void CK3::Title::resetHolder()
{
	holder.reset();
	holderID.reset();
}

void CK3::Title::addDFVassal(const std::shared_ptr<Title>& theVassal)
{
	if (theVassal)
		dfVassals[theVassal->getID()] = theVassal;
}

void CK3::Title::addGeneratedVassal(const std::shared_ptr<Title>& theVassal)
{
	if (theVassal)
		generatedVassals[theVassal->getName()] = theVassal;
}

void CK3::Title::dropTitleFromDFVassals(const long long titleID)
{
	if (!dfVassals.erase(titleID))
		Log(LogLevel::Warning) << "Dropping vassal " << titleID << " from " << name << " who doesn't have it!";
}

void CK3::Title::grantIndependence()
{
	if (dfLiege)
		dfLiege->dropTitleFromDFVassals(ID);
	resetDFLiege();
}

void CK3::Title::brickTitle()
{
	// The title is gone: no liege, no holder, and all vassals are free.
	grantIndependence();
	if (holder)
		holder->dropTitleFromDomain(ID);
	else
		Log(LogLevel::Warning) << "Bricking " << name << " without holder!";
	resetHolder();

	std::vector<std::shared_ptr<Title>> freedVassals;
	for (const auto& [vassalID, vassal]: dfVassals)
		if (vassal)
			freedVassals.emplace_back(vassal);
		else
			Log(LogLevel::Warning) << "Granting independence to " << vassalID << " that's not linked!";
	for (const auto& vassal: freedVassals)
		vassal->grantIndependence();
	dfVassals.clear();
}

void CK3::Title::relinkDeFactoVassals()
{
	// When one ruler holds both a duchy and a county in it under some king, the save makes both direct vassals of the kingdom.
	// We move such counties under their de jure duchy, so secondary titles keep their own vassals and don't end up landless.
	if (name.starts_with("c_") || name.starts_with("b_"))
		return;

	std::set<long long> dropList;
	for (const auto& [vassalID, vassal]: dfVassals)
	{
		if (!vassal || !vassal->areDFLiegeAndDJLiegeSet() || vassal->areDFLiegeAndDJLiegeSame())
			continue;
		if (!holder || !holder->getDomain())
		{
			Log(LogLevel::Warning) << name << " has vassals but its holder has no domain?";
			continue;
		}
		std::set<std::string> holderTitles;
		for (const auto& title: holder->getDomain()->getDomain())
			if (title)
				holderTitles.insert(title->getName());
		if (holderTitles.contains(vassal->getDFLiege()->getName()) && holderTitles.contains(vassal->getDJLiege()->getName()))
		{
			const auto newLiege = vassal->getDJLiege();
			vassal->setDFLiege(newLiege);
			newLiege->addDFVassal(vassal);
			dropList.insert(vassalID);
		}
	}
	for (const auto vassalID: dropList)
		dropTitleFromDFVassals(vassalID);
}

int CK3::Title::flagDeJureHREProvinces() const
{
	// Flagging de jure land alone loses a ton of it when duchies break away, so we flag de jure and de facto counties both,
	// all the way down. The flag lives on the county details.
	auto counter = 0;
	for (const auto& vassal: djVassals | std::views::values)
		if (vassal)
			counter += vassal->flagDeJureHREProvinces();
	for (const auto& vassal: dfVassals | std::views::values)
		if (vassal)
			counter += vassal->flagDeJureHREProvinces();
	if (getLevel() != LEVEL::COUNTY || !countyDetail)
		return counter;
	if (!countyDetail->isDeJureHRE())
	{
		countyDetail->setDeJureHRE();
		++counter;
	}
	return counter;
}

std::map<std::string, std::shared_ptr<CK3::Title>> CK3::Title::coalesceDFCounties() const
{
	std::map<std::string, std::shared_ptr<Title>> counties;
	for (const auto& vassal: dfVassals | std::views::values)
	{
		if (!vassal)
			continue;
		const auto& vassalCounties = vassal->coalesceDFCounties();
		counties.insert(vassalCounties.begin(), vassalCounties.end());
	}
	counties.insert(ownedDFCounties.begin(), ownedDFCounties.end());
	return counties;
}

std::map<std::string, std::shared_ptr<CK3::Title>> CK3::Title::coalesceDJCounties() const
{
	std::map<std::string, std::shared_ptr<Title>> counties;
	for (const auto& vassal: djVassals | std::views::values)
	{
		if (!vassal)
			continue;
		const auto& vassalCounties = vassal->coalesceDJCounties();
		counties.insert(vassalCounties.begin(), vassalCounties.end());
	}
	counties.insert(ownedDJCounties.begin(), ownedDJCounties.end());
	return counties;
}

void CK3::Title::congregateDFCounties()
{
	for (const auto& vassal: dfVassals | std::views::values)
	{
		if (!vassal)
			continue;
		const auto& vassalCounties = vassal->coalesceDFCounties();
		ownedDFCounties.insert(vassalCounties.begin(), vassalCounties.end());
	}
}

void CK3::Title::congregateDJCounties()
{
	for (const auto& vassal: djVassals | std::views::values)
	{
		if (!vassal)
			continue;
		const auto& vassalCounties = vassal->coalesceDJCounties();
		ownedDJCounties.insert(vassalCounties.begin(), vassalCounties.end());
	}
}
