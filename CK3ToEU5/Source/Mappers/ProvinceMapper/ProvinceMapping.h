#ifndef PROVINCE_MAPPING_H
#define PROVINCE_MAPPING_H
#include "Parser.h"

namespace mappers
{
class ProvinceMapping: commonItems::parser
{
  public:
	ProvinceMapping() = default;
	explicit ProvinceMapping(std::istream& theStream);

	[[nodiscard]] const auto& getCK3Provinces() const { return ck3Provinces; }
	[[nodiscard]] const auto& getEU5Locations() const { return eu5Locations; }

  private:
	void registerKeys();

	std::vector<int> ck3Provinces;			// CK3 province IDs, which are barony provinces. Counties come later, from landed titles.
	std::vector<std::string> eu5Locations; // EU5 location names, not IDs. IDs shift between EU5 versions, names don't (as much).
};
} // namespace mappers

#endif // PROVINCE_MAPPING_H
