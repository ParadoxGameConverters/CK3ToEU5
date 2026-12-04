#ifndef EU5_COAT_OF_ARMS_MANAGER_H
#define EU5_COAT_OF_ARMS_MANAGER_H
#include "ModLoader/ModFilesystem.h"
#include <filesystem>
#include <map>
#include <memory>
#include <set>
#include <string>

/* CK3's coats of arms come along as they are: EU5 draws coats the same way, from the same kind of definition. We only write them
 * out in full (a coat built on its title's parent coat takes what it doesn't say itself from there), and bring along the CK3
 * textures they use that EU5 doesn't have.
 */

namespace CK3
{
class CoatOfArms;
}

namespace EU5
{
class Country;

class CoatOfArmsManager
{
  public:
	void importCoats(const std::map<std::string, std::shared_ptr<Country>>& countries,
		 const commonItems::ModFilesystem& ck3FS,
		 const commonItems::ModFilesystem& eu5FS);

	[[nodiscard]] const auto& getTexturesToCopy() const { return texturesToCopy; } // mod path -> CK3 file

	// The body of an EU5 coat_of_arms entry, everything between its braces.
	[[nodiscard]] static std::string writeCoat(const CK3::CoatOfArms& coat, const std::string& indent);
	// Every texture the coat draws with, as gfx/coat_of_arms/<folder>/<texture>.
	[[nodiscard]] static std::set<std::string> getTextures(const CK3::CoatOfArms& coat);

  private:
	std::map<std::filesystem::path, std::filesystem::path> texturesToCopy;
};
} // namespace EU5

#endif // EU5_COAT_OF_ARMS_MANAGER_H
