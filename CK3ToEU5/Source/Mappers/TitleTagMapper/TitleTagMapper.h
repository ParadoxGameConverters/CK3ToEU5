#ifndef TITLE_TAG_MAPPER_H
#define TITLE_TAG_MAPPER_H
#include "Parser.h"
#include "TitleTagMapping.h"
#include <filesystem>
#include <map>
#include <set>

/* TitleTagMapper hands out an EU5 tag for every CK3 title that becomes a country. In order: a title we've already seen keeps its
 * tag; a capital match (tag_mappings.txt capitals = { ... }); a title match; and failing all that a generated tag.
 * Every tag is handed out once - when the mapped tag is taken, the next matching link is tried, then generation.
 *
 * Generated tags look like Z00, Z01 ... Z0Z, Z10 ... and never collide with a tag EU5 already knows: the caller registers
 * every EU5 tag (setup countries, formables, whatever else it loaded) through registerReservedTags() before asking.
 */

namespace mappers
{
class TitleTagMapper: commonItems::parser
{
  public:
	TitleTagMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	void registerReservedTags(const std::set<std::string>& eu5Tags) { reservedTags.insert(eu5Tags.begin(), eu5Tags.end()); }
	void registerTitle(const std::string& ck3Title, const std::string& eu5Tag);

	// Only fails on an empty title. Failure is not an option otherwise!
	[[nodiscard]] std::optional<std::string> getTagForTitle(const std::string& ck3Title, const std::string& eu5Capital = {});

	[[nodiscard]] const auto& getRegisteredTitleTags() const { return registeredTitleTags; }
	[[nodiscard]] const auto& getMappings() const { return mappings; }

  private:
	void registerKeys();
	[[nodiscard]] std::string generateNewTag();

	std::vector<TitleTagMapping> mappings;
	std::map<std::string, std::string> registeredTitleTags; // We store already mapped countries here.
	std::set<std::string> usedTags;								  // Tags we handed out.
	std::set<std::string> reservedTags;							  // Tags EU5 already has. Generated tags stay away from these.

	char generatedTagPrefix = 'Z';
	char generatedTagMidfix = '0';
	char generatedTagSuffix = '0';
};
} // namespace mappers

#endif // TITLE_TAG_MAPPER_H
