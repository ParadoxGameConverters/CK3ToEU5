#ifndef COUNTRY_TEMPLATE_MAPPER_H
#define COUNTRY_TEMPLATE_MAPPER_H
#include "CountryTemplateMapping.h"
#include "Parser.h"
#include <filesystem>
#include <vector>

/* CountryTemplateMapper reads country_template_map.txt: which of vanilla's setup templates (main_menu/setup/templates,
 * catholic_monarchy, eurasian_tribe...) a converted country includes, by its government, religion, where its capital is and whether
 * it has a coast. The template brings what vanilla countries get from it - laws, estate privileges, parliament, societal values.
 * First match wins.
 */

namespace mappers
{
class CountryTemplateMapper: commonItems::parser
{
  public:
	CountryTemplateMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> getTemplate(const CountryProfile& profile) const;

  private:
	void registerKeys();

	std::vector<CountryTemplateMapping> mappings;
};
} // namespace mappers

#endif // COUNTRY_TEMPLATE_MAPPER_H
