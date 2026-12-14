#ifndef CK3_ARTIFACT_H
#define CK3_ARTIFACT_H
#include "Date.h"
#include "Parser.h"
#include <optional>

/* 150994946={ name="Prize Necklace" description="..." type=necklace rarity=illustrious owner=17047666 quality=90
 *   history={ entries={ { type=inherited date=1317.9.25 } { type=prize_created date=1236.1.21 } } } }
 *
 * An artifact is as old as the oldest entry of its history.
 */

namespace CK3
{
class Artifact: commonItems::parser
{
  public:
	using commonItems::parser::foundScalar;
	Artifact() = default;
	explicit Artifact(std::istream& theStream);

	[[nodiscard]] const auto& getName() const { return name; }
	[[nodiscard]] const auto& getDescription() const { return description; }
	[[nodiscard]] const auto& getType() const { return type; }		// necklace, sword, book...
	[[nodiscard]] const auto& getRarity() const { return rarity; } // common, masterwork, famed, illustrious
	[[nodiscard]] const auto& getOwnerID() const { return ownerID; }
	[[nodiscard]] auto getQuality() const { return quality; }
	[[nodiscard]] const auto& getCreationDate() const { return creationDate; } // the oldest date in its history

	// What the player reads of a CK3 text: no link and formatting codes, no save escapes.
	[[nodiscard]] static std::string cleanUpText(const std::string& text);

  private:
	void registerKeys();

	parser historyParser;
	parser entryParser;

	std::string name;
	std::string description;
	std::string type;
	std::string rarity;
	std::optional<long long> ownerID;
	int quality = 0;
	std::optional<date> creationDate;
};
} // namespace CK3

#endif // CK3_ARTIFACT_H
