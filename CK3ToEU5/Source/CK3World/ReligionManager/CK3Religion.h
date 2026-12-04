#ifndef CK3_RELIGION_H
#define CK3_RELIGION_H
#include "Parser.h"
#include <map>
#include <vector>

/* religion={ religions={ 8={ religion_type=christianity_religion tag="christianity_religion" family=rf_abrahamic faiths={ 13 14 } } } }
 * The top of the tree: a religion holds faiths, and since CK3 1.20 those faiths hold rites.
 */

namespace CK3
{
class Faith;
class Religion: commonItems::parser
{
  public:
	using commonItems::parser::foundScalar;
	Religion() = default;
	Religion(std::istream& theStream, long long theID);

	[[nodiscard]] auto getID() const { return ID; }
	[[nodiscard]] const auto& getName() const { return tag; }
	[[nodiscard]] const auto& getFamily() const { return family; }
	[[nodiscard]] const auto& getFaithIDs() const { return faithIDs; }
	[[nodiscard]] const auto& getFaiths() const { return faiths; }

	void setFaiths(const std::map<long long, std::shared_ptr<Faith>>& theFaiths) { faiths = theFaiths; }

  private:
	void registerKeys();

	long long ID = 0;
	std::string tag;
	std::string family;
	std::vector<long long> faithIDs;
	std::map<long long, std::shared_ptr<Faith>> faiths;
};
} // namespace CK3

#endif // CK3_RELIGION_H
