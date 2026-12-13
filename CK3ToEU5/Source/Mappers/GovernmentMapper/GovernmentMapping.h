#ifndef GOVERNMENT_MAPPING_H
#define GOVERNMENT_MAPPING_H
#include "Parser.h"
#include <map>
#include <set>

namespace mappers
{
class GovernmentMapping: commonItems::parser
{
  public:
	GovernmentMapping() = default;
	explicit GovernmentMapping(std::istream& theStream);

	[[nodiscard]] bool matchGovernment(const std::string& ck3Government, const std::string& ck3Title = {}) const;

	[[nodiscard]] const auto& getEU5GovernmentType() const { return eu5GovernmentType; }
	[[nodiscard]] const auto& getCK3Governments() const { return ck3Governments; }
	[[nodiscard]] const auto& getCK3Title() const { return ck3Title; }
	[[nodiscard]] const auto& getReforms() const { return reforms; }
	[[nodiscard]] const auto& getHeirSelection() const { return heirSelection; }
	[[nodiscard]] const auto& getLaws() const { return laws; } // law -> policy: the_papacy is for the Pope alone

  private:
	void registerKeys();

	std::string eu5GovernmentType;
	std::set<std::string> ck3Governments;
	std::optional<std::string> ck3Title;
	std::vector<std::string> reforms; // In file order, no duplicates.
	std::optional<std::string> heirSelection;
	std::map<std::string, std::string> laws;
};
} // namespace mappers

#endif // GOVERNMENT_MAPPING_H
