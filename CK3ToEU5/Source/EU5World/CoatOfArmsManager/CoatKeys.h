#ifndef EU5_COAT_KEYS_H
#define EU5_COAT_KEYS_H
#include "Parser.h"
#include <set>

namespace EU5
{
class CoatKeys: commonItems::parser
{
  public:
	explicit CoatKeys(std::istream& theStream);

	[[nodiscard]] const auto& getKeys() const { return keys; }

  private:
	void registerKeys();

	std::set<std::string> keys;
};
} // namespace EU5

#endif // EU5_COAT_KEYS_H
