#ifndef REGNAL_NAME_MAPPING_H
#define REGNAL_NAME_MAPPING_H
#include "Parser.h"
#include <set>

namespace mappers
{
class RegnalNameMapping: commonItems::parser
{
  public:
	RegnalNameMapping() = default;
	explicit RegnalNameMapping(std::istream& theStream);

	[[nodiscard]] const auto& getEU5RegnalName() const { return eu5RegnalName; }
	[[nodiscard]] const auto& getCK3RegnalNames() const { return ck3RegnalNames; }

  private:
	void registerKeys();

	std::string eu5RegnalName;
	std::set<std::string> ck3RegnalNames;
};
} // namespace mappers

#endif // REGNAL_NAME_MAPPING_H
