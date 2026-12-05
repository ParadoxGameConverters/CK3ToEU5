#ifndef START_DATE_MAPPER_H
#define START_DATE_MAPPER_H
#include "Date.h"
#include "Parser.h"
#include <filesystem>

/* StartDateMapper reads start_date.txt, the manual start date option. The date must sit within EU5's own limits
 * (1337.4.1 - 1836.12.31) and exist in a leap-year-less calendar; anything else falls back to 1337.4.1 with an error in the log.
 */

namespace mappers
{
class StartDateMapper: commonItems::parser
{
  public:
	StartDateMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] const auto& getStartDate() const { return startDate; }

	static inline const date EU5_START_DATE{1337, 4, 1};
	static inline const date EU5_END_DATE{1836, 12, 31};

  private:
	void registerKeys();
	void validateDate();
	void fallbackToDefault();

	int year = 0;
	int month = 0;
	int day = 0;
	date startDate = EU5_START_DATE;
};
} // namespace mappers

#endif // START_DATE_MAPPER_H
