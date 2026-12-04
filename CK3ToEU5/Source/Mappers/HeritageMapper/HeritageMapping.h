#ifndef HERITAGE_MAPPING_H
#define HERITAGE_MAPPING_H
#include "Parser.h"

namespace mappers
{
class HeritageMapping: commonItems::parser
{
  public:
	HeritageMapping() = default;
	explicit HeritageMapping(std::istream& theStream);

	[[nodiscard]] const auto& getHeritage() const { return heritage; }
	[[nodiscard]] const auto& getEU5CultureGroups() const { return eu5CultureGroups; }

  private:
	void registerKeys();

	std::string heritage;
	std::vector<std::string> eu5CultureGroups; // in file order, the more specific group first.
};
} // namespace mappers

#endif // HERITAGE_MAPPING_H
