#ifndef CK3_CONFEDERATION_MANAGER_H
#define CK3_CONFEDERATION_MANAGER_H
#include "Color.h"
#include "Confederation.h"
#include "Parser.h"
#include <map>

namespace CK3
{
class CharacterManager;
class DynastyManager;
class CoatOfArmsManager;
class ConfederationManager: commonItems::parser
{
  public:
	ConfederationManager() = default;

	void loadConfederations(std::istream& theStream, const commonItems::Color::Factory& colorFactory);
	void linkCharacters(const CharacterManager& characterManager) const;
	void linkHouses(const DynastyManager& dynastyManager) const;
	void linkCoats(const CoatOfArmsManager& coatManager) const;

	[[nodiscard]] const auto& getConfederations() const { return confederations; }
	[[nodiscard]] std::shared_ptr<Confederation> getConfederation(long long theID) const;

  private:
	void registerKeys(const commonItems::Color::Factory& colorFactory);

	parser databaseParser;

	std::map<long long, std::shared_ptr<Confederation>> confederations;
};
} // namespace CK3

#endif // CK3_CONFEDERATION_MANAGER_H
