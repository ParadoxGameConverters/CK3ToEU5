#ifndef EU5_AGE_H
#define EU5_AGE_H
#include "Parser.h"
#include <optional>

/* age_1_traditions = { year = 1 ... }: an age, and the year it begins in. */

namespace EU5
{
class Age: commonItems::parser
{
  public:
	explicit Age(std::istream& theStream);

	[[nodiscard]] const auto& getYear() const { return year; }

  private:
	void registerKeys();

	std::optional<int> year; // the year the age begins in
};
} // namespace EU5

#endif // EU5_AGE_H
