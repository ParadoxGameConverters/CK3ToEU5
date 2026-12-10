#ifndef START_DATE_MAPPER_H
#define START_DATE_MAPPER_H
#include "Date.h"
#include "Parser.h"
#include <filesystem>

/* StartDateMapper reads start_date.txt, the manual start date option. The date must sit within EU5's own limits
 * (1337.4.1 - 1836.12.31) and exist in a leap-year-less calendar; anything else falls back to 1337.4.1 with an error in the log.
 * The Crusader Universalis option starts on the CK3 save's own date instead, however early, as that's the whole point of it.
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
	// The save's own date, kept even before 1337. Only past EU5's end does the world start on 1337.4.1 instead.
	[[nodiscard]] static date startOnSaveDate(const date& saveDate);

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
