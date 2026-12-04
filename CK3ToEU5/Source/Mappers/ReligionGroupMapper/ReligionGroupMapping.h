#ifndef RELIGION_GROUP_MAPPING_H
#define RELIGION_GROUP_MAPPING_H
#include "Parser.h"
#include <set>

namespace mappers
{
class ReligionGroupMapping: commonItems::parser
{
  public:
	ReligionGroupMapping() = default;
	explicit ReligionGroupMapping(std::istream& theStream);

	[[nodiscard]] const auto& getEU5ReligionGroup() const { return eu5ReligionGroup; }
	[[nodiscard]] const auto& getCK3Religions() const { return ck3Religions; }

  private:
	void registerKeys();

	std::string eu5ReligionGroup;
	std::set<std::string> ck3Religions; // CK3 religions (christianity_religion) and religion families (rf_abrahamic) alike.
};
} // namespace mappers

#endif // RELIGION_GROUP_MAPPING_H
