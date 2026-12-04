#include "CoatOfArmsManager.h"
#include "CoatOfArmsManager/CK3CoatOfArms.h"
#include "CountryManager/EU5Country.h"
#include "Log.h"
#include "TitleManager/Title.h"
#include <ranges>
#include <sstream>

namespace
{
const std::string coaFolder = "gfx/coat_of_arms/";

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

void outInstance(std::ostream& output, const CK3::EmblemInstance& instance, const std::string& indent)
{
	output << indent << "instance = {";
	outNumbers(output, "position", instance.getPosition());
	outNumbers(output, "scale", instance.getScale());
	outNumbers(output, "offset", instance.getOffset());
	if (instance.getRotation() != 0.0)
		output << " rotation = " << instance.getRotation();
	if (instance.getDepth() != 0.0)
		output << " depth = " << instance.getDepth();
	output << " }\n";
}

void outEmblem(std::ostream& output, const std::string& key, const CK3::Emblem& emblem, const std::string& indent)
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
	for (const auto& instance: emblem.getInstances())
		outInstance(output, instance, indent + "\t");
	output << indent << "}\n";
}
} // namespace

std::string EU5::CoatOfArmsManager::writeCoat(const CK3::CoatOfArms& coat, const std::string& indent)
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
		outEmblem(output, "textured_emblem", emblem, indent);
	for (const auto& emblem: emblemSource.getColoredEmblems())
		outEmblem(output, "colored_emblem", emblem, indent);
	for (const auto& sub: emblemSource.getSubs())
		if (sub)
		{
			output << indent << "sub = {\n";
			output << writeCoat(*sub, indent + "\t");
			output << indent << "}\n";
		}
	for (const auto& instance: emblemSource.getInstances())
		outInstance(output, instance, indent);
	return output.str();
}

std::set<std::string> EU5::CoatOfArmsManager::getTextures(const CK3::CoatOfArms& coat)
{
	std::set<std::string> textures;
	const auto& base = withPattern(coat);
	if (base.getPattern())
		textures.emplace(coaFolder + "patterns/" + *base.getPattern());
	const auto addEmblems = [&textures](const CK3::CoatOfArms& source) {
		for (const auto& emblem: source.getTexturedEmblems())
			if (emblem.getTexture())
				textures.emplace(coaFolder + "textured_emblems/" + *emblem.getTexture());
		for (const auto& emblem: source.getColoredEmblems())
			if (emblem.getTexture())
				textures.emplace(coaFolder + "colored_emblems/" + *emblem.getTexture());
		for (const auto& sub: source.getSubs())
			if (sub)
				textures.merge(getTextures(*sub));
	};
	addEmblems(coat);
	addEmblems(base);
	return textures;
}

void EU5::CoatOfArmsManager::importCoats(const std::map<std::string, std::shared_ptr<Country>>& countries,
	 const commonItems::ModFilesystem& ck3FS,
	 const commonItems::ModFilesystem& eu5FS)
{
	Log(LogLevel::Info) << "-> Copying out the heralds' work.";
	std::set<std::string> textures;
	auto coats = 0;
	for (const auto& country: countries | std::views::values)
	{
		const auto& title = country->getSourceTitle();
		if (!title || !title->getCoat())
			continue;
		country->getDetails().coatOfArms = writeCoat(*title->getCoat(), "\t");
		textures.merge(getTextures(*title->getCoat()));
		++coats;
	}

	auto missing = 0;
	for (const auto& texture: textures)
	{
		if (eu5FS.GetActualFileLocation("main_menu/" + texture))
			continue; // EU5 has it already.
		if (const auto& ck3File = ck3FS.GetActualFileLocation(texture))
			texturesToCopy.emplace(std::filesystem::path("main_menu") / texture, *ck3File);
		else
		{
			Log(LogLevel::Warning) << "Neither EU5 nor CK3 has " << texture << ". Coats using it will miss a piece.";
			++missing;
		}
	}
	Log(LogLevel::Info) << "<> " << coats << " coats of arms, " << texturesToCopy.size() << " CK3 textures to bring along, " << missing << " lost.";
}
