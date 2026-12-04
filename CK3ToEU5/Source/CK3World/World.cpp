#include "World.h"
#include "Configuration.h"
#include "ConverterVersion.h"
#include "Log.h"

CK3::World::World(const std::shared_ptr<Configuration>& theConfiguration, const commonItems::ConverterVersion& converterVersion)
{
	Log(LogLevel::Info) << "*** Hello CK3, Deus Vult! ***";
	Log(LogLevel::Progress) << "5 %";

	Log(LogLevel::Info) << "*** Good-bye CK3, rest in peace. ***";
	Log(LogLevel::Progress) << "40 %";
}
