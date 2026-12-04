#ifndef CK3_RELIGION_MANAGER_H
#define CK3_RELIGION_MANAGER_H
#include "CK3Faith.h"
#include "CK3Religion.h"
#include "CK3Rite.h"
#include "Color.h"
#include "Parser.h"
#include <map>

/* Three save blocks, one tree: religion={ religions={...} }, faiths={ database={...} } and rites={ database={...} }.
 * Religions list their faiths, faiths point back at their religion, rites point at their faith. We link all of it both ways,
 * and also hand faiths their religious head titles by name (k_papal_state), as that's what the religion mappings look for.
 */

namespace CK3
{
class TitleManager;
class ReligionManager: commonItems::parser
{
  public:
	ReligionManager() = default;

	void loadReligions(std::istream& theStream);
	void loadFaiths(std::istream& theStream, const commonItems::Color::Factory& colorFactory);
	void loadRites(std::istream& theStream, const commonItems::Color::Factory& colorFactory);

	void linkFaithsIntoReligions() const;
	void linkReligionsIntoFaiths() const;
	void linkFaithsIntoRites() const;
	void linkRitesIntoFaiths() const;
	void linkReligiousHeads(const TitleManager& titleManager) const;

	[[nodiscard]] const auto& getReligions() const { return religions; }
	[[nodiscard]] const auto& getFaiths() const { return faiths; }
	[[nodiscard]] const auto& getRites() const { return rites; }
	[[nodiscard]] std::shared_ptr<Religion> getReligion(long long theID) const;
	[[nodiscard]] std::shared_ptr<Faith> getFaith(long long theID) const;
	[[nodiscard]] std::shared_ptr<Rite> getRite(long long theID) const;

  private:
	void registerReligionKeys();
	void registerDatabaseKeys(const std::function<void(const std::string&, std::istream&)>& entryFunction);

	parser religionsParser;
	parser databaseParser;

	std::map<long long, std::shared_ptr<Religion>> religions;
	std::map<long long, std::shared_ptr<Faith>> faiths;
	std::map<long long, std::shared_ptr<Rite>> rites;
};
} // namespace CK3

#endif // CK3_RELIGION_MANAGER_H
