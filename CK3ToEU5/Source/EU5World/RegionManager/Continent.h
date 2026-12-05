#ifndef EU5_CONTINENT_H
#define EU5_CONTINENT_H
#include "SuperRegion.h"

namespace EU5
{
class Continent: commonItems::parser
{
  public:
	Continent() = default;
	explicit Continent(std::istream& theStream);

	[[nodiscard]] const auto& getSuperRegions() const { return superRegions; }
	[[nodiscard]] bool continentContainsLocation(const std::string& location) const;


  private:
	void registerKeys();

	std::map<std::string, std::shared_ptr<SuperRegion>> superRegions;
};
} // namespace EU5

#endif // EU5_CONTINENT_H