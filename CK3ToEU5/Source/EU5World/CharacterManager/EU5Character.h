#ifndef EU5_CHARACTER_H
#define EU5_CHARACTER_H
#include "Date.h"
#include <memory>
#include <optional>
#include <string>
#include <vector>

/* An EU5 character for 05_characters.txt. Names are localization keys; we write the localization for the ones EU5 doesn't have.
 * Keys are ours: ck3_<CK3 character id>, so they never clash with vanilla's swe_birger_jarl and friends.
 */

namespace CK3
{
class CoatOfArms;
}

namespace EU5
{
struct CharacterDetails
{
	std::string firstNameKey;
	std::string lastNameKey;
	std::string nicknameKey;
	std::string culture;
	std::string religion;
	date birthDate;
	std::optional<date> deathDate;
	bool female = false;
	std::string dynasty; // dynasty key: EU5's own, or ours from 04_dynasties
	std::string birthLocation;
	int adm = 0;
	int dip = 0;
	int mil = 0;
	std::vector<std::string> rulerTraits;
	std::string father; // character keys
	std::string mother;
	std::string spouse;
	std::string tag;
	std::string estate; // nobles, clergy... empty for country characters
};

class Character
{
  public:
	Character() = default;
	explicit Character(std::string theKey): key(std::move(theKey)) {}

	[[nodiscard]] const auto& getKey() const { return key; }
	[[nodiscard]] const auto& getDetails() const { return details; }
	[[nodiscard]] auto& getDetails() { return details; }
	[[nodiscard]] const auto& getSourceID() const { return sourceID; }

	void setSourceID(long long theID) { sourceID = theID; }

  private:
	std::string key;
	CharacterDetails details;
	std::optional<long long> sourceID; // the CK3 character
};

struct Dynasty
{
	std::string key;
	std::string nameKey;
	std::string home;										// a location
	std::optional<long long> sourceID;				// the CK3 house
	std::shared_ptr<CK3::CoatOfArms> sourceCoat; // the CK3 house's, or its dynasty's
	bool vanilla = false;								// one of EU5's own, defined there already; only its coat may be ours
};
} // namespace EU5

#endif // EU5_CHARACTER_H
