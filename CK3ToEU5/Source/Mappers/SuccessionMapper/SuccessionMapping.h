#ifndef SUCCESSION_MAPPING_H
#define SUCCESSION_MAPPING_H
#include "Parser.h"
#include <set>

namespace mappers
{
class SuccessionMapping: commonItems::parser
{
  public:
	SuccessionMapping() = default;
	explicit SuccessionMapping(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> match(const std::string& ck3SuccessionLaw, const std::string& ck3GenderLaw) const;

	[[nodiscard]] const auto& getEU5HeirSelection() const { return eu5HeirSelection; }
	[[nodiscard]] const auto& getCK3SuccessionLaws() const { return ck3SuccessionLaws; }
	[[nodiscard]] const auto& getCK3GenderLaws() const { return ck3GenderLaws; }

  private:
	void registerKeys();

	std::string eu5HeirSelection;
	std::set<std::string> ck3SuccessionLaws;
	std::set<std::string> ck3GenderLaws; // Empty means any.
};
} // namespace mappers

#endif // SUCCESSION_MAPPING_H
