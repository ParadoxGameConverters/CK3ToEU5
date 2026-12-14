#ifndef EU5_CULTURE_GROUP_PARSER_H
#define EU5_CULTURE_GROUP_PARSER_H
#include "Parser.h"

namespace EU5
{
class CultureGroupParser: commonItems::parser
{
  public:
	using commonItems::parser::foundScalar; // Was it a lone value (123=none) where the block should be?
	using commonItems::parser::getScalar;
	explicit CultureGroupParser(std::istream& theStream);

  private:
	void registerKeys();
};
} // namespace EU5

#endif // EU5_CULTURE_GROUP_PARSER_H
