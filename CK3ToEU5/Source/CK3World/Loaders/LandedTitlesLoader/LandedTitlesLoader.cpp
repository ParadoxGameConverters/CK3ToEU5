#include "LandedTitlesLoader.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

void CK3::LandedTitlesLoader::loadLandedTitles(const commonItems::ModFilesystem& modFS, const commonItems::Color::Factory& colorFactory)
{
	registerKeys(colorFactory);
	for (const auto& file: modFS.GetAllFilesInFolder("common/landed_titles"))
	{
		if (file.extension() != ".txt")
			continue;
		parseFile(file);
	}
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << landedTitles.size() << " landed titles loaded.";
}

void CK3::LandedTitlesLoader::loadLandedTitles(std::istream& theStream, const commonItems::Color::Factory& colorFactory)
{
	registerKeys(colorFactory);
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK3::LandedTitlesLoader::registerKeys(const commonItems::Color::Factory& colorFactory)
{
	registerRegex(R"((h|e|k|d|c|b)_[A-Za-z0-9_\-\']+)", [this, &colorFactory](const std::string& titleName, std::istream& theStream) {
		const auto newTitle = std::make_shared<LandedTitle>(theStream, titleName, colorFactory);
		if (newTitle->foundScalar())
			return;
		fileTitle(newTitle);
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem); // @scripted_values and whatnot.
}

void CK3::LandedTitlesLoader::fileTitle(const std::shared_ptr<LandedTitle>& theTitle)
{
	for (const auto& nestedTitle: theTitle->getNestedTitles())
		fileTitle(nestedTitle);
	theTitle->clearNestedTitles();

	landedTitles[theTitle->getName()] = theTitle; // overwriting whatever was there before.
}

std::shared_ptr<CK3::LandedTitle> CK3::LandedTitlesLoader::getLandedTitle(const std::string& titleName) const
{
	if (const auto& titleItr = landedTitles.find(titleName); titleItr != landedTitles.end())
		return titleItr->second;
	return nullptr;
}

std::set<std::string> CK3::LandedTitlesLoader::getDeJureCounties(const std::string& titleName) const
{
	std::set<std::string> counties;
	const auto& title = getLandedTitle(titleName);
	if (!title)
		return counties;
	if (titleName.starts_with("c_"))
	{
		counties.emplace(titleName);
		return counties;
	}
	for (const auto& vassal: title->getDeJureVassals())
	{
		if (vassal == titleName)
			continue; // A title listed as its own vassal would have us looking forever.
		const auto& vassalCounties = getDeJureCounties(vassal);
		counties.insert(vassalCounties.begin(), vassalCounties.end());
	}
	return counties;
}

std::set<int> CK3::LandedTitlesLoader::getProvinceIDs(const std::string& titleName) const
{
	std::set<int> provinceIDs;
	const auto& title = getLandedTitle(titleName);
	if (!title)
		return provinceIDs;
	if (title->getProvinceID())
		provinceIDs.emplace(*title->getProvinceID());
	for (const auto& vassal: title->getDeJureVassals())
	{
		if (vassal == titleName)
			continue;
		const auto& vassalProvinces = getProvinceIDs(vassal);
		provinceIDs.insert(vassalProvinces.begin(), vassalProvinces.end());
	}
	return provinceIDs;
}
