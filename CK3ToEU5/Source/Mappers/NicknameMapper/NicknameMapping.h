#ifndef NICKNAME_MAPPING_H
#define NICKNAME_MAPPING_H
#include "Parser.h"
#include <set>

namespace mappers
{
class NicknameMapping: commonItems::parser
{
  public:
	NicknameMapping() = default;
	explicit NicknameMapping(std::istream& theStream);

	[[nodiscard]] const auto& getEU5Nickname() const { return eu5Nickname; }
	[[nodiscard]] const auto& getCK3Nicknames() const { return ck3Nicknames; }

  private:
	void registerKeys();

	std::string eu5Nickname;
	std::set<std::string> ck3Nicknames;
};
} // namespace mappers

#endif // NICKNAME_MAPPING_H
