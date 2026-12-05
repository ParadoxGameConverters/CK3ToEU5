#ifndef EU5_AGE_LOADER_H
#define EU5_AGE_LOADER_H
#include "Date.h"
#include "ModLoader/ModFilesystem.h"
#include "Parser.h"
#include <map>
#include <string>

/* EU5's ages, from in_game/common/age: age_1_traditions = { year = 1 } through age_6_revolutions = { year = 1737 }. The setup
 * must say which one the world starts in, and with a start date anywhere between 1337 and 1836, that's not always the first.
 */

namespace EU5
{
class AgeLoader: commonItems::parser
{
  public:
	void loadAges(const commonItems::ModFilesystem& modFS);
	void loadAges(std::istream& theStream);

	[[nodiscard]] const auto& getAges() const { return ages; } // name -> starting year
	[[nodiscard]] std::string getAgeForDate(const date& theDate) const;

  private:
	void registerKeys();

	std::map<std::string, int> ages;
};
} // namespace EU5

#endif // EU5_AGE_LOADER_H
