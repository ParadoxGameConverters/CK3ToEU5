#include "outCharacters.h"
#include "CommonFunctions.h"
#include "outFile.h"
#include "outSetup/outSetup.h"

void OUT::outCharacter(std::ostream& output, const EU5::Character& character)
{
	const auto& details = character.getDetails();
	output << "\t" << character.getKey() << " = {\n";
	output << "\t\tfirst_name = { name = " << details.firstNameKey << " }\n";
	if (!details.lastNameKey.empty())
		output << "\t\tlast_name = { name = " << details.lastNameKey << " }\n";
	if (!details.nicknameKey.empty())
		output << "\t\tnickname = { name = " << details.nicknameKey << " }\n";
	if (!details.culture.empty())
		output << "\t\tculture = " << details.culture << "\n";
	if (!details.religion.empty())
		output << "\t\treligion = " << details.religion << "\n";
	if (details.female)
		output << "\t\tfemale = yes\n";
	output << "\t\tadm = " << details.adm << " dip = " << details.dip << " mil = " << details.mil << "\n";
	output << "\t\tbirth_date = " << details.birthDate << "\n";
	if (details.deathDate)
		output << "\t\tdeath_date = " << *details.deathDate << "\n";
	if (!details.birthLocation.empty())
		output << "\t\tbirth = " << details.birthLocation << "\n";
	for (const auto& trait: details.rulerTraits)
		output << "\t\truler_trait = " << trait << "\n";
	if (!details.dynasty.empty())
		output << "\t\tdynasty = " << details.dynasty << "\n";
	if (!details.father.empty())
		output << "\t\tfather = " << details.father << "\n";
	if (!details.mother.empty())
		output << "\t\tmother = " << details.mother << "\n";
	if (!details.spouse.empty())
		output << "\t\tspouse = " << details.spouse << "\n";
	if (!details.estate.empty())
		output << "\t\testate = " << details.estate << "\n";
	if (!details.tag.empty())
		output << "\t\ttag = " << details.tag << "\n";
	output << "\t}\n";
}

void OUT::outCharacters(std::ostream& output,
	 const std::vector<std::pair<std::string, EU5::VanillaBlock>>& vanillaCharacters,
	 const std::vector<std::shared_ptr<EU5::Character>>& characters)
{
	output << "character_db = {\n";
	for (const auto& [key, block]: vanillaCharacters)
		output << "\t" << block.toString(key) << "\n";
	for (const auto& character: characters)
		outCharacter(output, *character);
	output << "}\n";
}

void OUT::outDynasties(std::ostream& output, const std::vector<EU5::Dynasty>& dynasties)
{
	output << "include = \"setup/1337/04_dynasties\"\n\n";
	output << "dynasty_manager = {\n";
	for (const auto& dynasty: dynasties)
	{
		if (dynasty.vanilla)
			continue; // EU5 defines it, in the file included above.
		output << "\t" << dynasty.key << " = {\n";
		output << "\t\tname = { name = " << dynasty.nameKey << " }\n";
		if (!dynasty.home.empty())
			output << "\t\thome = " << dynasty.home << "\n";
		output << "\t}\n";
	}
	output << "}\n";
}

void OUT::exportCharacters(const std::filesystem::path& outputName,
	 const std::vector<std::pair<std::string, EU5::VanillaBlock>>& vanillaCharacters,
	 const std::vector<std::shared_ptr<EU5::Character>>& characters,
	 const std::vector<EU5::Dynasty>& dynasties)
{
	const auto setupPath = std::filesystem::path("main_menu/setup") / setupFolderName;

	auto dynastyOutput = openOutputFile(outputName, setupPath / "04_dynasties.txt");
	outDynasties(dynastyOutput, dynasties);
	dynastyOutput.close();

	auto characterOutput = openOutputFile(outputName, setupPath / "05_characters.txt");
	outCharacters(characterOutput, vanillaCharacters, characters);
	characterOutput.close();
}
