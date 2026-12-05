#ifndef OUT_WORLD_H
#define OUT_WORLD_H
#include "Configuration.h"
#include "ConverterVersion.h"
#include "EU5World/EU5World.h"

namespace OUT
{
void exportWorld(const Configuration& configuration, const EU5::World& world, const commonItems::ConverterVersion& converterVersion);
void exportVersion(const std::filesystem::path& outputName, const commonItems::ConverterVersion& converterVersion);
} // namespace OUT

#endif // OUT_WORLD_H
