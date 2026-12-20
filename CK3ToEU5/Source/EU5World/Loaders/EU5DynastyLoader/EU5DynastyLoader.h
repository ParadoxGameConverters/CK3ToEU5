#ifndef EU5_DYNASTY_LOADER_H
#define EU5_DYNASTY_LOADER_H
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <set>
#include <string>

/* EU5's own dynasties, from main_menu/setup/1337/04_dynasties.txt:
 *   dynasty_manager = { bjalbo_atten_dynasty = { name = { name = bjalbo_atten_dynasty } home = linkoping } ... }
 * Our own 04_dynasties includes that file, so they are all there in the game for a CK3 house to become.
 */

namespace EU5
{
class DynastyLoader: commonItems::parser
{
  public:
	void loadDynasties(const commonItems::ModFilesystem& modFS);
	void loadDynasties(std::istream& theStream);

	[[nodiscard]] const auto& getDynasties() const { return dynasties; }

  private:
	void registerKeys();

	parser dynastiesParser;

	std::set<std::string> dynasties;
};
} // namespace EU5

#endif // EU5_DYNASTY_LOADER_H
