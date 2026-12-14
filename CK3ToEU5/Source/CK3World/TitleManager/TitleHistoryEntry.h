#ifndef CK3_TITLE_HISTORY_ENTRY_H
#define CK3_TITLE_HISTORY_ENTRY_H
#include "Parser.h"
#include <optional>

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
