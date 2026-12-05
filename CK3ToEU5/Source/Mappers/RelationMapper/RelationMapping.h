#ifndef RELATION_MAPPING_H
#define RELATION_MAPPING_H
#include "Parser.h"
#include <set>

namespace mappers
{
class RelationMapping: commonItems::parser
{
  public:
	RelationMapping() = default;
	explicit RelationMapping(std::istream& theStream);

	[[nodiscard]] const auto& getEU5Relation() const { return eu5Relation; }
	[[nodiscard]] const auto& getCK3Relations() const { return ck3Relations; }
	[[nodiscard]] auto isOneWay() const { return oneWay; }

  private:
	void registerKeys();

	std::string eu5Relation;
	std::set<std::string> ck3Relations;
	bool oneWay = false;
};
} // namespace mappers

#endif // RELATION_MAPPING_H
