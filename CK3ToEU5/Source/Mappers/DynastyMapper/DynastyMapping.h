#ifndef DYNASTY_MAPPING_H
#define DYNASTY_MAPPING_H
#include "Parser.h"
#include <set>

namespace mappers
{
class DynastyMapping: commonItems::parser
{
  public:
	DynastyMapping() = default;
	explicit DynastyMapping(std::istream& theStream);

	[[nodiscard]] const auto& getEU5Dynasty() const { return eu5Dynasty; }
	[[nodiscard]] const auto& getCK3Keys() const { return ck3Keys; }

  private:
	void registerKeys();

	std::string eu5Dynasty;
	std::set<std::string> ck3Keys;
};
} // namespace mappers

#endif // DYNASTY_MAPPING_H
