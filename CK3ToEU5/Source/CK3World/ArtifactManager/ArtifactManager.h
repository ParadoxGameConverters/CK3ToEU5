#ifndef CK3_ARTIFACT_MANAGER_H
#define CK3_ARTIFACT_MANAGER_H
#include "Date.h"
#include <istream>
#include <map>
#include <optional>
#include <string>

/* The save's artifacts: crowns, swords, books, tapestries. We keep what EU5 could make a work of art of: what it is, who has it,
 * how fine it is and since when it exists. The rest (modifiers, durability, visuals) is CK3's.
 * artifacts={ artifacts={ 150994946={ name="Prize Necklace" description="..." type=necklace rarity=illustrious owner=17047666
 *   quality=90 history={ entries={ { type=inherited date=1317.9.25 } ... { type=prize_created date=1236.1.21 } } } } } }
 */

namespace CK3
{
struct Artifact
{
	std::string name;
	std::string description;
	std::string type;	  // necklace, sword, book...
	std::string rarity; // common, masterwork, famed, illustrious
	std::optional<long long> owner;
	int quality = 0;
	std::optional<date> creationDate; // the oldest date in its history
};

class ArtifactManager
{
  public:
	void loadArtifacts(std::istream& theStream);

	[[nodiscard]] const auto& getArtifacts() const { return artifacts; }

	// What the player reads of a CK3 text: no link and formatting codes, no save escapes.
	[[nodiscard]] static std::string cleanUpText(const std::string& text);

  private:
	std::map<long long, Artifact> artifacts;
};
} // namespace CK3

#endif // CK3_ARTIFACT_MANAGER_H
