#ifndef DYNASTY_MAPPER_H
#define DYNASTY_MAPPER_H
#include "Parser.h"
#include <filesystem>
#include <map>
#include <set>

/* DynastyMapper reads dynasty_map.txt: which of EU5's own dynasties a CK3 house is. A house is known by its key into
 * common/dynasty_houses (house_habsburg), or, when it is the house its dynasty started with, by its dynasty's name key (dynn_Piast).
 * Houses founded in play are nobody's in EU5 and come along as dynasties of their own. First link wins.
 */

namespace mappers
{
class DynastyMapper: commonItems::parser
{
  public:
	DynastyMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	// A link to a dynasty EU5 doesn't have would leave its people with none: those links go, with a warning.
	void dropUnknownDynasties(const std::set<std::string>& eu5Dynasties);

	// The house's key first, then its dynasty's name key; either may be empty.
	[[nodiscard]] std::optional<std::string> getEU5Dynasty(const std::string& houseKey, const std::string& dynastyName) const;

  private:
	void registerKeys();

	std::map<std::string, std::string> ck3ToEU5DynastyMap;
};
} // namespace mappers

#endif // DYNASTY_MAPPER_H
