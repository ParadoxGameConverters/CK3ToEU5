#ifndef RELATION_MAPPER_H
#define RELATION_MAPPER_H
#include "Parser.h"
#include <filesystem>
#include <map>
#include <optional>

/* RelationMapper reads relation_map.txt: which of the scripted relations between CK3 characters (rival, friend, grudge...) the
 * realms they rule carry into EU5, as a rivalry (eu5 = rival) or as an opinion one has of the other (eu5 = opinion_good_relations).
 * CK3's rivalries and friendships are mutual; a one_way relation (a grudge) is only felt by the one holding it.
 */

namespace mappers
{
struct EU5Relation
{
	std::string relation; // rival, or an opinion type
	bool oneWay = false;
	bool operator==(const EU5Relation& rhs) const = default;
};

class RelationMapper: commonItems::parser
{
  public:
	RelationMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] std::optional<EU5Relation> getEU5Relation(const std::string& ck3Relation) const;

  private:
	void registerKeys();

	std::map<std::string, EU5Relation> relations; // ck3 -> eu5
};
} // namespace mappers

#endif // RELATION_MAPPER_H
