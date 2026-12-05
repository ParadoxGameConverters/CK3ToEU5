#ifndef ART_MAPPER_H
#define ART_MAPPER_H
#include "Parser.h"
#include <filesystem>
#include <map>
#include <optional>
#include <set>

/* ArtMapper reads art_map.txt: which CK3 artifacts become EU5 works of art. rarity says which rarities are fine enough
 * (famed, illustrious); a link says which EU5 work of art type (in_game/common/artist_work) a CK3 artifact type becomes.
 * An artifact of a rarity or a type the file doesn't name stays behind.
 */

namespace mappers
{
class ArtMapper: commonItems::parser
{
  public:
	ArtMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] bool isFineEnough(const std::string& rarity) const { return rarities.contains(rarity); }
	[[nodiscard]] std::optional<std::string> getEU5Type(const std::string& ck3Type) const;

  private:
	void registerKeys();

	std::set<std::string> rarities;
	std::map<std::string, std::string> types; // ck3 -> eu5
};
} // namespace mappers

#endif // ART_MAPPER_H
