#ifndef VASSAL_SPLITOFF_MAPPER_H
#define VASSAL_SPLITOFF_MAPPER_H
#include "Parser.h"
#include <filesystem>

// configurables/vassal_splitoff.txt: sensitivity = 100. Higher sensitivity splits off smaller vassals.
namespace mappers
{
class VassalSplitoffMapper: commonItems::parser
{
  public:
	VassalSplitoffMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] double getFactor() const; // multiplies the land share a vassal needs to go its own way.

  private:
	void registerKeys();

	int sensitivity = 100;
};
} // namespace mappers

#endif // VASSAL_SPLITOFF_MAPPER_H
