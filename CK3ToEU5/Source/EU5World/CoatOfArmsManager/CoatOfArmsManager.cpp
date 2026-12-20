#include "CoatOfArmsManager.h"
#include "CharacterManager/EU5Character.h"
#include "CoatKeys.h"
#include "CoatOfArmsManager/CK3CoatOfArms.h"
#include "CommonRegexes.h"
#include "CountryManager/EU5Country.h"
#include "Log.h"
#include "TitleManager/Title.h"
#include <fstream>
#include <ranges>
#include <sstream>

namespace
{
const std::string coaFolder = "gfx/coat_of_arms/";
// The width a square CK3 texture is scaled to on a 3:2 EU5 flag, so that it stays square.
constexpr double squareToFlag = 2.0 / 3.0;

// A coat built on a parent says only what it does differently. Depth guards against a coat that is its own ancestor.
const CK3::CoatOfArms& withPattern(const CK3::CoatOfArms& coat, int depth = 0)
{
	if (coat.getPattern() || !coat.getParent() || depth > 10)
		return coat;
	return withPattern(*coat.getParent(), depth + 1);
}

void outColor(std::ostream& output, const std::string& key, const std::optional<commonItems::Color>& color)
{
	if (color)
		output << " " << key << " " << color->outputRgb();
}

void outNumbers(std::ostream& output, const std::string& key, const std::vector<double>& numbers)
{
	if (numbers.empty())
		return;
	output << " " << key << " = {";
	for (const auto number: numbers)
		output << " " << number;
	output << " }";
}

// Where a CK3 shield lands on EU5's canvas: x becomes left + width * x, y becomes top + height * y.
struct Fit
{
	double left = 0.0;
	double width = 1.0;
	double top = 0.0;
	double height = 1.0;
	bool square = false; // The shield lands on a square of pixels, not on a 3:2 flag.
	[[nodiscard]] bool isWhole() const { return width == 1.0 && height == 1.0; }
};
const Fit wholeCanvas;
const Fit wholeSquare{0.0, 1.0, 0.0, 1.0, true};
// EU5's own emblem textures are drawn narrowed for the 3:2 flag; on a square they are widened back.
constexpr double flagToSquare = 1.5;
// EU5 draws a dynasty's coat on a 3:2 flag too, and masks it to a shield 107 pixels wide in the middle of 192
// (gfx/interface/component_masks/mask_coat_of_arms.dds). The CK3 shield goes into the largest square that shows there, centred.
constexpr double shieldWidth = 107.0 / 192.0;
constexpr double shieldHeight = shieldWidth * 1.5;
const Fit shieldOfTheMask{(1.0 - shieldWidth) / 2.0, shieldWidth, (1.0 - shieldHeight) / 2.0, shieldHeight, true};

void fitPoint(std::vector<double>& point, const Fit& fit)
{
	if (point.empty())
		point = {0.0, 0.0};
	point[0] = fit.left + fit.width * point[0];
	if (point.size() > 1)
		point[1] = fit.top + fit.height * point[1];
}

// An emblem's instances say where it is drawn (position); a sub-coat's instances where the sub-coat goes (offset).
void outInstance(std::ostream& output,
	 const CK3::EmblemInstance& instance,
	 const std::string& indent,
	 const double widthFactor = 1.0,
	 const Fit& fit = wholeCanvas,
	 const bool placesSub = false)
{
	output << indent << "instance = {";
	auto position = instance.getPosition();
	if (!position.empty())
		fitPoint(position, fit);
	outNumbers(output, "position", position);
	auto scale = instance.getScale();
	if (widthFactor * fit.width != 1.0 || fit.height != 1.0)
	{
		if (scale.empty())
			scale = {1.0, 1.0};
		scale[0] *= widthFactor * fit.width;
		if (scale.size() > 1)
			scale[1] *= fit.height;
	}
	outNumbers(output, "scale", scale);
	auto offset = instance.getOffset();
	if (placesSub && !fit.isWhole())
		fitPoint(offset, fit);
	outNumbers(output, "offset", offset);
	if (instance.getRotation() != 0.0)
		output << " rotation = " << instance.getRotation();
	if (instance.getDepth() != 0.0)
		output << " depth = " << instance.getDepth();
	output << " }\n";
}

void outEmblem(std::ostream& output, const std::string& key, const CK3::Emblem& emblem, const std::string& indent, const bool square, const Fit& fit)
{
	output << indent << key << " = {\n";
	if (emblem.getTexture())
		output << indent << "\ttexture = \"" << *emblem.getTexture() << "\"\n";
	output << indent << "\t";
	outColor(output, "color1", emblem.getColor1());
	outColor(output, "color2", emblem.getColor2());
	outColor(output, "color3", emblem.getColor3());
	output << "\n";
	if (!emblem.getMask().empty())
	{
		output << indent << "\tmask = {";
		for (const auto mask: emblem.getMask())
			output << " " << mask;
		output << " }\n";
	}
	// A square CK3 texture keeps its shape on the flag when narrowed, an EU5 one on a square when widened.
	auto widthFactor = 1.0;
	if (square && !fit.square)
		widthFactor = squareToFlag;
	else if (!square && fit.square)
		widthFactor = flagToSquare;
	for (const auto& instance: emblem.getInstances())
		outInstance(output, instance, indent + "\t", widthFactor, fit);
	// Without an instance CK3 fills the whole shield with it. A CK3 texture keeps its shape on the flag; on a square everything fills.
	const auto fillFactor = fit.square ? 1.0 : widthFactor;
	if ((fillFactor * fit.width != 1.0 || fit.height != 1.0) && emblem.getInstances().empty())
		output << indent << "\tinstance = { scale = { " << fillFactor * fit.width << " " << fit.height << " } }\n";
	output << indent << "}\n";
}

bool isSquare(const CK3::Emblem& emblem, const std::string& folder, const std::set<std::string>& squareTextures)
{
	return emblem.getTexture() && squareTextures.contains(coaFolder + folder + *emblem.getTexture());
}

void outFiller(std::ostream& output,
	 const std::string& indent,
	 const std::optional<commonItems::Color>& color,
	 const double left,
	 const double width,
	 const double top,
	 const double height)
{
	output << indent << "sub = {\n";
	output << indent << "\tpattern = \"pattern_solid.dds\"\n";
	output << indent << "\t";
	outColor(output, "color1", color);
	output << "\n";
	output << indent << "\tinstance = { offset = { " << left << " " << top << " } scale = { " << width << " " << height << " } }\n";
	output << indent << "}\n";
}

// Above and below the fitted shield the canvas shows on; a sub-coat that reaches the shield's top or bottom edge reaches on to the
// canvas's, in its own colour, so a quartered shield isn't banded by its background.
void outFillers(std::ostream& output, const std::string& indent, const CK3::CoatOfArms& sub, const Fit& fit)
{
	if (fit.top <= 0.0)
		return;
	const auto& color = sub.getColor1() ? sub.getColor1() : withPattern(sub).getColor1();
	auto instances = sub.getInstances();
	if (instances.empty())
		instances.emplace_back();
	for (const auto& instance: instances)
	{
		const auto& offset = instance.getOffset().size() > 1 ? instance.getOffset() : std::vector{0.0, 0.0};
		const auto& scale = instance.getScale().size() > 1 ? instance.getScale() : std::vector{1.0, 1.0};
		const auto left = fit.left + fit.width * offset[0];
		const auto width = fit.width * scale[0];
		if (offset[1] <= 0.0)
			outFiller(output, indent, color, left, width, 0.0, fit.top);
		if (offset[1] + scale[1] >= 1.0)
			outFiller(output, indent, color, left, width, fit.top + fit.height, 1.0 - fit.top - fit.height);
	}
}

// The coat's emblems and sub-coats go where fit puts the shield; the coat itself, when it is a sub-coat, where placement puts it.
std::string writeCoatBody(const CK3::CoatOfArms& coat,
	 const std::string& indent,
	 const std::set<std::string>& squareTextures,
	 const Fit& fit,
	 const Fit& placement)
{
	std::stringstream output;
	const auto& base = withPattern(coat);
	if (base.getPattern())
		output << indent << "pattern = \"" << *base.getPattern() << "\"\n";
	output << indent;
	outColor(output, "color1", coat.getColor1() ? coat.getColor1() : base.getColor1());
	outColor(output, "color2", coat.getColor2() ? coat.getColor2() : base.getColor2());
	outColor(output, "color3", coat.getColor3() ? coat.getColor3() : base.getColor3());
	output << "\n";

	// A coat with no emblems of its own shows its parent's.
	const auto& emblemSource = coat.getColoredEmblems().empty() && coat.getTexturedEmblems().empty() && coat.getSubs().empty() ? base : coat;
	for (const auto& emblem: emblemSource.getTexturedEmblems())
		outEmblem(output, "textured_emblem", emblem, indent, isSquare(emblem, "textured_emblems/", squareTextures), fit);
	for (const auto& emblem: emblemSource.getColoredEmblems())
		outEmblem(output, "colored_emblem", emblem, indent, isSquare(emblem, "colored_emblems/", squareTextures), fit);
	// A sub-coat is a canvas of its own: what it draws is placed within it, and it is placed where the shield went.
	for (const auto& sub: emblemSource.getSubs())
		if (sub)
		{
			outFillers(output, indent, *sub, fit);
			output << indent << "sub = {\n";
			output << writeCoatBody(*sub, indent + "\t", squareTextures, fit.square ? wholeSquare : wholeCanvas, fit);
			output << indent << "}\n";
		}
	for (const auto& instance: emblemSource.getInstances())
		outInstance(output, instance, indent, 1.0, placement, true);
	if (!placement.isWhole() && emblemSource.getInstances().empty()) // the whole shield
		output << indent << "instance = { offset = { " << placement.left << " " << placement.top << " } scale = { " << placement.width << " " << placement.height
				 << " } }\n";
	return output.str();
}
} // namespace

std::string EU5::CoatOfArmsManager::writeCoat(const CK3::CoatOfArms& coat, const std::string& indent, const std::set<std::string>& squareTextures)
{
	return writeCoatBody(coat, indent, squareTextures, wholeCanvas, wholeCanvas);
}

std::string EU5::CoatOfArmsManager::writeDynastyCoat(const CK3::CoatOfArms& coat, const std::string& indent, const std::set<std::string>& squareTextures)
{
	return writeCoatBody(coat, indent, squareTextures, shieldOfTheMask, wholeCanvas);
}

std::set<std::string> EU5::CoatOfArmsManager::getTextures(const CK3::CoatOfArms& coat)
{
	std::set<std::string> textures;
	const auto& base = withPattern(coat);
	if (base.getPattern())
		textures.emplace(coaFolder + "patterns/" + *base.getPattern());
	textures.merge(getEmblemTextures(coat));
	textures.merge(getEmblemTextures(base));
	return textures;
}

std::set<std::string> EU5::CoatOfArmsManager::getEmblemTextures(const CK3::CoatOfArms& coat)
{
	std::set<std::string> textures;
	for (const auto& emblem: coat.getTexturedEmblems())
		if (emblem.getTexture())
			textures.emplace(coaFolder + "textured_emblems/" + *emblem.getTexture());
	for (const auto& emblem: coat.getColoredEmblems())
		if (emblem.getTexture())
			textures.emplace(coaFolder + "colored_emblems/" + *emblem.getTexture());
	for (const auto& sub: coat.getSubs())
		if (sub)
			textures.merge(getTextures(*sub));
	return textures;
}

std::set<std::string> EU5::CoatOfArmsManager::readCoatKeys(std::istream& theStream)
{
	return CoatKeys(theStream).getKeys();
}

std::set<std::string> EU5::CoatOfArmsManager::getVanillaCoatKeys(const commonItems::ModFilesystem& eu5FS)
{
	std::set<std::string> keys;
	for (const auto& folder: {"main_menu/common/coat_of_arms/coat_of_arms", "main_menu/common/flag_definitions"})
		for (const auto& file: eu5FS.GetAllFilesInFolder(folder))
		{
			if (file.extension() != ".txt")
				continue;
			std::ifstream fileStream(file);
			keys.merge(readCoatKeys(fileStream));
		}
	return keys;
}

std::set<std::string> EU5::CoatOfArmsManager::bringTextures(const std::vector<std::shared_ptr<CK3::CoatOfArms>>& coats,
	 const commonItems::ModFilesystem& ck3FS,
	 const commonItems::ModFilesystem& eu5FS,
	 int& missing)
{
	std::set<std::string> textures;
	for (const auto& coat: coats)
		textures.merge(getTextures(*coat));

	std::set<std::string> broughtTextures;
	for (const auto& texture: textures)
	{
		if (eu5FS.GetActualFileLocation("main_menu/" + texture))
			continue; // EU5 has it already.
		if (const auto& ck3File = ck3FS.GetActualFileLocation(texture))
		{
			texturesToCopy.emplace(std::filesystem::path("main_menu") / texture, *ck3File);
			broughtTextures.emplace(texture);
		}
		else
		{
			Log(LogLevel::Warning) << "Neither EU5 nor CK3 has " << texture << ". Coats using it will miss a piece.";
			++missing;
		}
	}
	return broughtTextures;
}

void EU5::CoatOfArmsManager::importCoats(const std::map<std::string, std::shared_ptr<Country>>& countries,
	 const std::vector<Dynasty>& dynasties,
	 const commonItems::ModFilesystem& ck3FS,
	 const commonItems::ModFilesystem& eu5FS)
{
	Log(LogLevel::Info) << "-> Copying out the heralds' work.";
	// A CK3 realm that became one of EU5's own countries flies EU5's flag: Bavaria stays lozengy, whatever CK3 (or a heraldry mod)
	// drew for its title. EU5 knows a country's flag by a coat named after its tag or by a flag definition list of that name. Only
	// where EU5 has neither, and would make one up, does the CK3 coat come along.
	const auto& vanillaCoats = getVanillaCoatKeys(eu5FS);
	std::map<std::string, std::shared_ptr<CK3::CoatOfArms>> coatsToWrite;
	auto vanilla = 0;
	for (const auto& [tag, country]: countries)
		if (const auto& title = country->getSourceTitle(); title && title->getCoat())
		{
			if (vanillaCoats.contains(tag))
				++vanilla;
			else
				coatsToWrite.emplace(tag, title->getCoat());
		}

	std::vector<std::shared_ptr<CK3::CoatOfArms>> coats;
	for (const auto& coat: coatsToWrite | std::views::values)
		coats.emplace_back(coat);
	for (const auto& dynasty: dynasties)
		if (dynasty.sourceCoat)
			coats.emplace_back(dynasty.sourceCoat);
	auto missing = 0;
	const auto& squareTextures = bringTextures(coats, ck3FS, eu5FS, missing);

	for (const auto& [tag, coat]: coatsToWrite)
		countries.at(tag)->getDetails().coatOfArms = writeCoat(*coat, "\t", squareTextures);
	for (const auto& dynasty: dynasties)
		if (dynasty.sourceCoat)
			dynastyCoats.emplace(dynasty.key, writeDynastyCoat(*dynasty.sourceCoat, "\t", squareTextures));
	Log(LogLevel::Info) << "<> " << coatsToWrite.size() << " country and " << dynastyCoats.size() << " dynasty coats of arms, " << texturesToCopy.size()
							  << " CK3 textures to bring along, " << missing << " lost. " << vanilla << " countries keep EU5's own flag.";
}
