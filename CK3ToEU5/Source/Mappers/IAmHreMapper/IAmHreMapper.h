#ifndef I_AM_HRE_MAPPER_H
#define I_AM_HRE_MAPPER_H
#include "Parser.h"
#include <filesystem>

// configurables/i_am_hre.txt: hre_mechanics = e_hre. Which title gets HRE mechanics when the configuration says "Custom".
namespace mappers
{
class IAmHreMapper: commonItems::parser
{
  public:
	IAmHreMapper() = default;
	void loadMappingRules(const std::filesystem::path& filePath);
	void loadMappingRules(std::istream& theStream);

	[[nodiscard]] const auto& getHRE() const { return hre; }

  private:
	void registerKeys();

	std::string hre = "e_hre";
};
} // namespace mappers

#endif // I_AM_HRE_MAPPER_H
