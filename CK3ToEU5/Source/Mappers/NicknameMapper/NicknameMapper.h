#ifndef NICKNAME_MAPPER_H
#define NICKNAME_MAPPER_H
#include "Parser.h"
#include <filesystem>
#include <map>

/* NicknameMapper reads nickname_map.txt: which EU5 nickname a CK3 one is, where EU5 has it under another key (nick_the_old is
 * EU5's the_old). Nicknames EU5 knows by CK3's own key need no link, and those it doesn't know at all keep their CK3 text.
 * First link wins.
 */

namespace mappers
{
class NicknameMapper: commonItems::parser
{
  public:
	NicknameMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> getEU5Nickname(const std::string& ck3Nickname) const;

  private:
	void registerKeys();

	std::map<std::string, std::string> ck3ToEU5NicknameMap;
};
} // namespace mappers

#endif // NICKNAME_MAPPER_H
