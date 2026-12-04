#ifndef DEV_WEIGHTS_MAPPER_H
#define DEV_WEIGHTS_MAPPER_H
#include "Parser.h"
#include <filesystem>

/* DevWeightsMapper reads dev_weights.txt: the numbers that turn a CK3 barony and its county into EU5 development.
 * getBaronyDevelopment() is the file's formula: holding + (size level - 1) * size + building levels * building.
 * Spreading it over the EU5 locations a barony maps to is the caller's business.
 */

namespace mappers
{
class DevWeightsMapper: commonItems::parser
{
  public:
	DevWeightsMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] auto getDevFromHolding() const { return devFromHolding; }
	[[nodiscard]] auto getDevFromSize() const { return devFromSize; }
	[[nodiscard]] auto getDevFromBuilding() const { return devFromBuilding; }
	// Per point of CK3 county prosperity (0-100), once per location: a prosperous county is a developed one.
	[[nodiscard]] auto getDevFromProsperity() const { return devFromProsperity; }

	[[nodiscard]] double getBaronyDevelopment(int provinceSizeLevel, int buildingLevels) const;

  private:
	void registerKeys();

	// Same as the shipped file, in case it goes missing.
	double devFromHolding = 8;
	double devFromSize = 4;
	double devFromBuilding = 0.5;
	double devFromProsperity = 0.1;
};
} // namespace mappers

#endif // DEV_WEIGHTS_MAPPER_H
