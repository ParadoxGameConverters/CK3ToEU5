#ifndef CK3_WAR_SIDE_H
#define CK3_WAR_SIDE_H
#include "Parser.h"
#include <vector>

/* attacker={ participants={ { character=271056 } { character=134282902 } } }: one side of a war, and everyone fighting on it. */

namespace CK3
{
class WarSide: commonItems::parser
{
  public:
	explicit WarSide(std::istream& theStream);

	[[nodiscard]] const auto& getParticipants() const { return participants; }

  private:
	void registerKeys();

	parser participantParser;

	std::vector<long long> participants;
};
} // namespace CK3

#endif // CK3_WAR_SIDE_H
