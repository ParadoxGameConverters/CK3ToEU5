#ifndef CK3_ARTIFACT_MANAGER_H
#define CK3_ARTIFACT_MANAGER_H
#include "Artifact.h"
#include "Parser.h"
#include <map>

/* The save's artifacts: crowns, swords, books, tapestries. We keep what EU5 could make a work of art of: what it is, who has it,
 * how fine it is and since when it exists. The rest (modifiers, durability, visuals) is CK3's.
 * artifacts={ artifacts={ 150994946={ name="Prize Necklace" description="..." type=necklace rarity=illustrious owner=17047666
 *   quality=90 history={ entries={ { type=inherited date=1317.9.25 } ... { type=prize_created date=1236.1.21 } } } } } }
 */

namespace CK3
{
class ArtifactManager: commonItems::parser
{
  public:
	ArtifactManager() = default;

	void loadArtifacts(std::istream& theStream);

	[[nodiscard]] const auto& getArtifacts() const { return artifacts; }

  private:
	void registerKeys();

	parser artifactsParser;

	std::map<long long, Artifact> artifacts;
};
} // namespace CK3

#endif // CK3_ARTIFACT_MANAGER_H
