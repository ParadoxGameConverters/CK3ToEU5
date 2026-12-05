#ifndef SUCCESSION_MAPPER_H
#define SUCCESSION_MAPPER_H
#include "Parser.h"
#include "SuccessionMapping.h"
#include <filesystem>

/* SuccessionMapper reads succession_map.txt: CK3 succession law (plus, optionally, gender law) -> EU5 heir selection.
 * First match wins. No match means the caller uses the government default from GovernmentMapper.
 */

namespace mappers
{
class SuccessionMapper: commonItems::parser
{
  public:
	SuccessionMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> getHeirSelection(const std::string& ck3SuccessionLaw, const std::string& ck3GenderLaw = {}) const;

	[[nodiscard]] const auto& getMappings() const { return mappings; }

  private:
	void registerKeys();

	std::vector<SuccessionMapping> mappings;
};
} // namespace mappers

#endif // SUCCESSION_MAPPER_H
