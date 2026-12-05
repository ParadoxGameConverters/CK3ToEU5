#ifndef RELIGION_MAPPING_H
#define RELIGION_MAPPING_H
#include "Parser.h"
#include <set>

namespace mappers
{
class ReligionMapping: commonItems::parser
{
  public:
	ReligionMapping() = default;
	explicit ReligionMapping(std::istream& theStream);

	[[nodiscard]] const auto& getEU5Religion() const { return eu5Religion; }
	[[nodiscard]] const auto& getCK3Faiths() const { return ck3Faiths; }
	[[nodiscard]] const auto& getReligiousHead() const { return religiousHead; }
	[[nodiscard]] const auto& getEU5School() const { return eu5School; }

  private:
	void registerKeys();

	std::string eu5Religion;
	std::set<std::string> ck3Faiths; // CK3 faiths and rites alike, they share one namespace in saves.
	std::optional<std::string> religiousHead;
	std::optional<std::string> eu5School;
};
} // namespace mappers

#endif // RELIGION_MAPPING_H
