#ifndef ART_MAPPING_H
#define ART_MAPPING_H
#include "Parser.h"
#include <set>

namespace mappers
{
class ArtMapping: commonItems::parser
{
  public:
	ArtMapping() = default;
	explicit ArtMapping(std::istream& theStream);

	[[nodiscard]] const auto& getEU5Type() const { return eu5Type; }
	[[nodiscard]] const auto& getCK3Types() const { return ck3Types; }

  private:
	void registerKeys();

	std::string eu5Type;
	std::set<std::string> ck3Types;
};
} // namespace mappers

#endif // ART_MAPPING_H
