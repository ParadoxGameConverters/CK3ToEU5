#ifndef EU5_LANGUAGE_NAMES_H
#define EU5_LANGUAGE_NAMES_H
#include "Parser.h"
#include <vector>

/* One of a language's name lists (male_names, female_names, lowborn...), without the weights and triggers that sit among the names. */

namespace EU5
{
class LanguageNames: commonItems::parser
{
  public:
	explicit LanguageNames(std::istream& theStream);

	[[nodiscard]] const auto& getNames() const { return names; }

  private:
	void registerKeys();

	std::vector<std::string> names;
};
} // namespace EU5

#endif // EU5_LANGUAGE_NAMES_H
