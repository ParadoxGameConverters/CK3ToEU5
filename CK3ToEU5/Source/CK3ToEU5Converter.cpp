#include "CK3ToEU5Converter.h"
#include "CK3World/World.h"
#include "Configuration.h"
#include "ConverterVersion.h"
#include "EU5World/EU5World.h"
#include "Log.h"
#include "outWorld.h"
#include <memory>

void convertCK3ToEU5(const commonItems::ConverterVersion& converterVersion)
{
	Log(LogLevel::Progress) << "0 %";
	auto configuration = std::make_shared<Configuration>(converterVersion);
	Log(LogLevel::Info) << "<> Configuration imported.";
	Log(LogLevel::Progress) << "4 %";

	const CK3::World sourceWorld(configuration, converterVersion);
	const EU5::World destWorld(*configuration, sourceWorld);
	OUT::exportWorld(*configuration, destWorld, converterVersion);

	Log(LogLevel::Notice) << "* Conversion complete *";
	Log(LogLevel::Progress) << "100 %";
}
