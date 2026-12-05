#ifndef CK3_COUNTY_MANAGER_H
#define CK3_COUNTY_MANAGER_H
#include "CountyDetail.h"
#include "Parser.h"
#include <map>

namespace CK3
{
class CultureManager;
class ReligionManager;
class CountyManager: commonItems::parser
{
  public:
	CountyManager() = default;

	void loadCounties(std::istream& theStream);
	void linkCultures(const CultureManager& cultureManager) const;
	void linkRites(const ReligionManager& religionManager) const;

	[[nodiscard]] const auto& getCounties() const { return counties; }
	[[nodiscard]] std::shared_ptr<CountyDetail> getCounty(const std::string& countyName) const;

  private:
	void registerKeys();

	parser countiesParser;

	std::map<std::string, std::shared_ptr<CountyDetail>> counties;
};
} // namespace CK3

#endif // CK3_COUNTY_MANAGER_H
