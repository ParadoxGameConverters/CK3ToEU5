#ifndef TITLE_TAG_MAPPING_H
#define TITLE_TAG_MAPPING_H
#include "Parser.h"
#include <set>

namespace mappers
{
class TitleTagMapping: commonItems::parser
{
  public:
	TitleTagMapping() = default;
	explicit TitleTagMapping(std::istream& theStream);

	[[nodiscard]] std::optional<std::string> titleMatch(const std::string& ck3Title) const;
	[[nodiscard]] std::optional<std::string> capitalMatch(const std::string& eu5Capital) const;

	[[nodiscard]] const auto& getEU5Tag() const { return eu5Tag; }
	[[nodiscard]] const auto& getCK3Title() const { return ck3Title; }
	[[nodiscard]] const auto& getCapitals() const { return capitals; }

  private:
	void registerKeys();

	std::string eu5Tag;
	std::string ck3Title;
	std::set<std::string> capitals; // EU5 location names
};
} // namespace mappers

#endif // TITLE_TAG_MAPPING_H
