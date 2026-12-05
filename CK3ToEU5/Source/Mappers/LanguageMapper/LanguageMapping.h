#ifndef LANGUAGE_MAPPING_H
#define LANGUAGE_MAPPING_H
#include "Parser.h"
#include <set>

namespace mappers
{
class LanguageMapping: commonItems::parser
{
  public:
	LanguageMapping() = default;
	explicit LanguageMapping(std::istream& theStream);

	[[nodiscard]] const auto& getEU5Language() const { return eu5Language; }
	[[nodiscard]] const auto& getCK3Languages() const { return ck3Languages; }

  private:
	void registerKeys();

	std::string eu5Language; // a language or one of its dialects
	std::set<std::string> ck3Languages;
};
} // namespace mappers

#endif // LANGUAGE_MAPPING_H
