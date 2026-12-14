#ifndef CK3_TITLE_HISTORY_NAME_H
#define CK3_TITLE_HISTORY_NAME_H
#include "Date.h"
#include "Parser.h"

/* title_history_names={ { date=1.1.1 name="h_roman_empire" } }: what a title was renamed to, and when. */

namespace CK3
{
class TitleHistoryName: commonItems::parser
{
  public:
	explicit TitleHistoryName(std::istream& theStream);

	[[nodiscard]] const auto& getDate() const { return theDate; }
	[[nodiscard]] const auto& getName() const { return name; }

  private:
	void registerKeys();

	date theDate;
	std::string name;
};
} // namespace CK3

#endif // CK3_TITLE_HISTORY_NAME_H
