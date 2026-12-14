#ifndef CK3_TITLE_HISTORY_ENTRY_H
#define CK3_TITLE_HISTORY_ENTRY_H
#include "Parser.h"
#include <optional>

/* An entry of a title's history: 800.12.25=10313, a holder alone, or 814.1.28={ type=destroyed holder=10313 }.
 * A destroyed title names its last holder, but nobody holds it from that day on.
 */

namespace CK3
{
class TitleHistoryEntry: commonItems::parser
{
  public:
	using commonItems::parser::foundScalar;
	using commonItems::parser::getScalar;
	explicit TitleHistoryEntry(std::istream& theStream);

	[[nodiscard]] const auto& getHolderID() const { return holderID; }
	[[nodiscard]] auto isDestroyed() const { return destroyed; }

  private:
	void registerKeys();

	std::optional<long long> holderID;
	bool destroyed = false;
};
} // namespace CK3

#endif // CK3_TITLE_HISTORY_ENTRY_H
