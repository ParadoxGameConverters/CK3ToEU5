#ifndef REGNAL_NAME_MAPPER_H
#define REGNAL_NAME_MAPPER_H
#include "Parser.h"
#include <filesystem>
#include <map>

/* RegnalNameMapper reads regnal_name_map.txt: which EU5 name a CK3 regnal name is. CK3 names popes in latin (Hadrianus_regnal),
 * EU5 in english (name_adrian), and the papacy's next pope picks from EU5's list, so the count must be kept under EU5's key.
 * Names EU5 has as they are (Sixtus is name_sixtus) need no link. First link wins.
 */

namespace mappers
{
class RegnalNameMapper: commonItems::parser
{
  public:
	RegnalNameMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> getEU5RegnalName(const std::string& ck3RegnalName) const;

  private:
	void registerKeys();

	std::map<std::string, std::string> ck3ToEU5RegnalNameMap;
};
} // namespace mappers

#endif // REGNAL_NAME_MAPPER_H
