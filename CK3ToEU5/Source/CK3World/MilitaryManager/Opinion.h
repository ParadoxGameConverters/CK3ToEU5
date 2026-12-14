#ifndef CK3_OPINION_H
#define CK3_OPINION_H
#include "Parser.h"
#include <set>

namespace CK3
{
class Opinion: commonItems::parser
{
  public:
	explicit Opinion(std::istream& theStream);

	[[nodiscard]] auto getOwner() const { return owner; }
	[[nodiscard]] auto getTarget() const { return target; }
	[[nodiscard]] const auto& getRelations() const { return relations; }

  private:
	void registerKeys();

	parser relationsParser;

	long long owner = 0;
	long long target = 0;
	std::set<std::string> relations;
};
} // namespace CK3

#endif // CK3_OPINION_H
