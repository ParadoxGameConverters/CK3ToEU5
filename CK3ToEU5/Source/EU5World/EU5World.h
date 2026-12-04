#ifndef EU5_WORLD_H
#define EU5_WORLD_H
#include "CK3World/World.h"
#include "Configuration.h"

namespace EU5
{
class World
{
  public:
	World(const Configuration& configuration, const CK3::World& sourceWorld);
};
} // namespace EU5

#endif // EU5_WORLD_H
