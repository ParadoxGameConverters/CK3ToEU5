#ifndef CK3_WORLD_H
#define CK3_WORLD_H
#include "Configuration.h"
#include "ConverterVersion.h"
#include "Parser.h"

namespace CK3
{
class World: commonItems::parser
{
  public:
	World(const std::shared_ptr<Configuration>& theConfiguration, const commonItems::ConverterVersion& converterVersion);
};
} // namespace CK3

#endif // CK3_WORLD_H
