#ifndef CK3_RELATION_H
#define CK3_RELATION_H
#include "Date.h"
#include "Parser.h"
#include <optional>

/* { first=16963782 second=17025671 alliances={ { ... } } truce_1={ date=1328.4.5 name="..." } }, from the save's relations.
 * Two characters, whether they are allied, and when the truce between them ends.
 */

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
