#ifndef GOVERNMENT_MAPPER_H
#define GOVERNMENT_MAPPER_H
#include "GovernmentMapping.h"
#include "Parser.h"
#include <filesystem>

/* GovernmentMapper reads government_map.txt. Links with a ck3title are for that one title and are checked before any plain
 * government link; otherwise first match wins. The match hands back the whole mapping: EU5 government type, reforms (in file
 * order) and the default heir selection - the succession law from succession_map.txt overrides that last one.
 */

namespace mappers
{
class GovernmentMapper: commonItems::parser
{
  public:
	GovernmentMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::optional<GovernmentMapping> matchGovernment(const std::string& ck3Government, const std::string& ck3Title = {}) const;
	[[nodiscard]] std::optional<std::string> getEU5GovernmentType(const std::string& ck3Government, const std::string& ck3Title = {}) const;

	[[nodiscard]] const auto& getMappings() const { return mappings; }

  private:
	void registerKeys();

	std::vector<GovernmentMapping> mappings;
};
} // namespace mappers

#endif // GOVERNMENT_MAPPER_H
