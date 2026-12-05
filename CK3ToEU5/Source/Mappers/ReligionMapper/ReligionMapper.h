#ifndef RELIGION_MAPPER_H
#define RELIGION_MAPPER_H
#include "Parser.h"
#include <filesystem>
#include <map>
#include <optional>
#include <string>

/* ReligionMapper maps CK3 faiths and rites onto EU5 religions (and, for Islam and friends, EU5 religious schools) through
 * religion_map.txt. A faith whose religious head title has a link goes there first (the Pope's faith is catholic, whatever
 * it's called), then the faith or rite's own name decides.
 *
 * Since CK3 1.20 characters and counties follow RITES which belong to FAITHS. religion_map.txt lists every vanilla rite, but a
 * dynamic or modded one may be missing. What to do then is up to the caller, and it matters (flookie's bug): a rite of a mapped
 * faith may ask again with its faith's name, but a custom or reformed FAITH must never be folded into the faith it came from -
 * that's how insular heretics quietly turned catholic. Those get a generated EU5 religion (religion_group_map.txt).
 */

namespace mappers
{
class ReligionMapper: commonItems::parser
{
  public:
	ReligionMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> getEU5Religion(const std::string& ck3Faith, const std::string& ck3ReligiousHead = {}) const;
	[[nodiscard]] std::optional<std::string> getEU5School(const std::string& ck3Faith, const std::string& ck3ReligiousHead = {}) const;

  private:
	struct EU5ReligionTarget
	{
		std::string religion;
		std::optional<std::string> school;
	};

	void registerKeys();
	[[nodiscard]] std::optional<EU5ReligionTarget> findTarget(const std::string& ck3Faith, const std::string& ck3ReligiousHead) const;

	std::map<std::string, EU5ReligionTarget> ck3FaithToEU5Map;		 // ck3 faith or rite -> EU5
	std::map<std::string, EU5ReligionTarget> religiousHeadToEU5Map; // ck3 religious head title -> EU5
};
} // namespace mappers

#endif // RELIGION_MAPPER_H
