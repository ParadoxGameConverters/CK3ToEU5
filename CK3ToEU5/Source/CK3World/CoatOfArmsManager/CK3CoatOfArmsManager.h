#ifndef CK3_COAT_OF_ARMS_MANAGER_H
#define CK3_COAT_OF_ARMS_MANAGER_H
#include "CK3CoatOfArms.h"
#include "Color.h"
#include "Parser.h"
#include <map>

namespace CK3
{
class TitleManager;
class CoatOfArmsManager: commonItems::parser
{
  public:
	CoatOfArmsManager() = default;

	void loadCoats(std::istream& theStream, const commonItems::Color::Factory& colorFactory);
	void linkParents(const TitleManager& titleManager) const;

	[[nodiscard]] const auto& getCoats() const { return coats; }
	[[nodiscard]] std::shared_ptr<CoatOfArms> getCoat(long long theID) const;

  private:
	void registerKeys(const commonItems::Color::Factory& colorFactory);

	parser databaseParser;

	std::map<long long, std::shared_ptr<CoatOfArms>> coats;
};
} // namespace CK3

#endif // CK3_COAT_OF_ARMS_MANAGER_H
