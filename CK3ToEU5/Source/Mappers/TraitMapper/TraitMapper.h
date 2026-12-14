#ifndef TRAIT_MAPPER_H
#define TRAIT_MAPPER_H
#include "Parser.h"
#include <filesystem>
#include <map>
#include <set>

/* TraitMapper reads trait_map.txt: per EU5 trait category (ruler, general, health), per EU5 trait, the weight each CK3 trait adds.
 *
 * getEU5Traits() adds up the weights of the CK3 traits a character has for every EU5 trait in the category. A -99 weight vetoes
 * the trait outright. Whatever scores above 0 is a candidate; we hand back the best ones (highest score first, ties alphabetical),
 * at most maxTraits of them. maxTraits 0 means all candidates.
 */

namespace mappers
{
class TraitMapper: commonItems::parser
{
  public:
	TraitMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::vector<std::string> getEU5Traits(const std::string& category, const std::set<std::string>& ck3Traits, size_t maxTraits = 0) const;

	[[nodiscard]] const auto& getCategories() const { return categories; }

	static constexpr int VETO = -99;

  private:
	void registerKeys();
	void parseWeights(const std::string& eu5Trait, std::istream& theStream);

	parser traitParser;

	std::string currentCategory;
	// category -> EU5 trait -> CK3 trait -> weight
	std::map<std::string, std::map<std::string, std::map<std::string, int>>> categories;
};
} // namespace mappers

#endif // TRAIT_MAPPER_H
