#ifndef CK3_CULTURE_MANAGER_H
#define CK3_CULTURE_MANAGER_H
#include "CK3Culture.h"
#include "Color.h"
#include "Parser.h"
#include <map>

namespace CK3
{
class LocalizationLoader;
class CultureManager: commonItems::parser
{
  public:
	CultureManager() = default;

	void loadCultures(std::istream& theStream, const commonItems::Color::Factory& colorFactory);
	void linkParents() const;
	void localizeCultures(const LocalizationLoader& localizationLoader) const;

	[[nodiscard]] const auto& getCultures() const { return cultures; }
	[[nodiscard]] std::shared_ptr<Culture> getCulture(long long theID) const;

  private:
	void registerKeys(const commonItems::Color::Factory& colorFactory);

	parser culturesParser;

	std::map<long long, std::shared_ptr<Culture>> cultures;
};
} // namespace CK3

#endif // CK3_CULTURE_MANAGER_H
