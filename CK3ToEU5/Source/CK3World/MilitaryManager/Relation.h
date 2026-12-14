#ifndef CK3_RELATION_H
#define CK3_RELATION_H
#include "Date.h"
#include "Parser.h"
#include <optional>

namespace CK3
{
class Relation: commonItems::parser
{
  public:
	explicit Relation(std::istream& theStream);

	[[nodiscard]] auto getFirst() const { return first; }
	[[nodiscard]] auto getSecond() const { return second; }
	[[nodiscard]] auto isAllied() const { return allied; }
	[[nodiscard]] const auto& getTruceEnd() const { return truceEnd; }

  private:
	void registerKeys();

	parser truceParser;

	long long first = 0;
	long long second = 0;
	bool allied = false;
	std::optional<date> truceEnd;
};
} // namespace CK3

#endif // CK3_RELATION_H
