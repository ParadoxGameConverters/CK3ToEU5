#ifndef BUILDING_MAPPING_H
#define BUILDING_MAPPING_H
#include "Parser.h"

namespace mappers
{
class BuildingMapping: commonItems::parser
{
  public:
	BuildingMapping() = default;
	explicit BuildingMapping(std::istream& theStream);

	// ck3Family is the CK3 building name with its level cut off (castle_training_grounds), level is that level.
	[[nodiscard]] bool match(const std::string& ck3Family, int level) const;

	[[nodiscard]] const auto& getEU5Building() const { return eu5Building; }
	[[nodiscard]] const auto& getCK3Patterns() const { return ck3Patterns; }
	[[nodiscard]] auto getMinLevel() const { return minLevel; }

	// * matches any run of characters, including none. Everything else matches itself.
	[[nodiscard]] static bool wildcardMatch(const std::string& pattern, const std::string& name);

  private:
	void registerKeys();

	std::string eu5Building; // "none" is a real value: matched, but doesn't convert.
	std::vector<std::string> ck3Patterns;
	int minLevel = 0;
};
} // namespace mappers

#endif // BUILDING_MAPPING_H
