#ifndef EU5_ART_MANAGER_H
#define EU5_ART_MANAGER_H
#include "ArtMapper/ArtMapper.h"
#include "Date.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

/* The finest artifacts of CK3's rulers become works of art in EU5 (11_art.txt), kept in the capital of the realm the ruler
 * converted into. The name and description CK3 gave them come along as localization; the date it was made moves with the start
 * like birthdays do.
 */

namespace CK3
{
class ArtifactManager;
}

namespace EU5
{
class Country;

struct WorkOfArt
{
	std::string type; // regalia, weapon, chronicle...
	std::string key;	// localization key of the name; key_desc is the description
	std::string location;
	int quality = 0;
	date creationDate;
	bool operator==(const WorkOfArt& rhs) const = default;
};

class ArtManager
{
  public:
	void importArtifacts(const std::map<std::string, std::shared_ptr<Country>>& countries,
		 const CK3::ArtifactManager& artifactManager,
		 const mappers::ArtMapper& artMapper,
		 const date& conversionDate,
		 const date& startDate);

	[[nodiscard]] const auto& getWorksOfArt() const { return worksOfArt; }
	[[nodiscard]] const auto& getLocalizations() const { return localizations; }

  private:
	std::vector<WorkOfArt> worksOfArt;
	std::map<std::string, std::map<std::string, std::string>> localizations; // key -> language -> text
};
} // namespace EU5

#endif // EU5_ART_MANAGER_H
