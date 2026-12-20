#ifndef EU5_COAT_OF_ARMS_MANAGER_H
#define EU5_COAT_OF_ARMS_MANAGER_H
#include "ModLoader/ModFilesystem.h"
#include <filesystem>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

/* A CK3 realm that became one of EU5's own countries keeps EU5's flag: a coat named after its tag, or a flag definition list of that
 * name. Every other country's CK3 coat comes along.
 *
 * CK3's coats of arms come along as they are: EU5 draws coats the same way, from the same kind of definition. We only write them
 * out in full (a coat built on its title's parent coat takes what it doesn't say itself from there), and bring along the CK3
 * textures they use that EU5 doesn't have.
 *
 * The canvas differs, though. A CK3 coat is a square shield, an EU5 one a 3:2 flag (768x512), and EU5's own emblem textures are
 * drawn 3:2 to match. A square CK3 texture put on the flag as it is comes out half again as wide as it should. So every emblem
 * drawn with a texture we bring from CK3 is narrowed to two thirds, around the same centre: a lion stays a lion.
 *
 * Every CK3 house we bring along as a dynasty brings its coat too, as the save has it: a player's house often wears one they drew
 * themselves. EU5 knows a dynasty's coat by the dynasty's key. It draws that coat on a 3:2 flag as well, and masks all but a
 * shield in the middle of it, a little over half the flag wide. So the whole CK3 shield goes into the largest square that shows
 * there: everything the coat draws, and every sub-coat it places, moves in and shrinks to fit. A sub-coat is then square again, so
 * what it draws within stays as CK3 has it. On these squares it is EU5's own textures, drawn narrowed for the flag, that are
 * widened back by half. Above and below the square the flag would show its own colour; a quarter that reaches the top or the
 * bottom of the shield reaches on to the flag's edge instead.
 */

namespace CK3
{
class CoatOfArms;
}

namespace EU5
{
class Country;
struct Dynasty;

class CoatOfArmsManager
{
  public:
	void importCoats(const std::map<std::string, std::shared_ptr<Country>>& countries,
		 const std::vector<Dynasty>& dynasties,
		 const commonItems::ModFilesystem& ck3FS,
		 const commonItems::ModFilesystem& eu5FS);

	[[nodiscard]] const auto& getTexturesToCopy() const { return texturesToCopy; } // mod path -> CK3 file
	[[nodiscard]] const auto& getDynastyCoats() const { return dynastyCoats; }		 // dynasty key -> coat body

	// The body of an EU5 coat_of_arms entry, everything between its braces.
	// squareTextures are those we bring from CK3, as getTextures names them; emblems drawn with them are narrowed to fit the flag.
	[[nodiscard]] static std::string writeCoat(const CK3::CoatOfArms& coat, const std::string& indent, const std::set<std::string>& squareTextures = {});
	// The same for a dynasty's coat: the CK3 shield goes in the middle of the flag, where EU5's shield mask lets it show.
	[[nodiscard]] static std::string writeDynastyCoat(const CK3::CoatOfArms& coat, const std::string& indent, const std::set<std::string>& squareTextures = {});
	// Every texture the coat draws with, as gfx/coat_of_arms/<folder>/<texture>.
	[[nodiscard]] static std::set<std::string> getTextures(const CK3::CoatOfArms& coat);
	// The textures of the emblems the coat itself lists, and of its sub-coats. Not its pattern, nor anything of its parent's.
	[[nodiscard]] static std::set<std::string> getEmblemTextures(const CK3::CoatOfArms& coat);
	// The names of EU5's coats of arms and flag definition lists. A country whose tag is among them has a flag of EU5's own.
	[[nodiscard]] static std::set<std::string> getVanillaCoatKeys(const commonItems::ModFilesystem& eu5FS);
	[[nodiscard]] static std::set<std::string> readCoatKeys(std::istream& theStream);

  private:
	// Finds every texture the coats draw with and lines up the CK3 ones EU5 lacks for copying. Returns those, and counts the lost.
	[[nodiscard]] std::set<std::string> bringTextures(const std::vector<std::shared_ptr<CK3::CoatOfArms>>& coats,
		 const commonItems::ModFilesystem& ck3FS,
		 const commonItems::ModFilesystem& eu5FS,
		 int& missing);

	std::map<std::filesystem::path, std::filesystem::path> texturesToCopy;
	std::map<std::string, std::string> dynastyCoats;
};
} // namespace EU5

#endif // EU5_COAT_OF_ARMS_MANAGER_H
