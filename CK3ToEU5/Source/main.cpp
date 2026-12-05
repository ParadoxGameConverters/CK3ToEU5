#include "CK3ToEU5Converter.h"
#include "ConverterVersion.h"
#include "Log.h"
#include <exception>
#include <fstream>

int main(const int argc, [[maybe_unused]] const char* argv[])
{
	try
	{
		std::ofstream clearLog("log.txt");
		clearLog.close();

		commonItems::ConverterVersion converterVersion;
		converterVersion.loadVersion("configurables/version.txt");

		Log(LogLevel::Info) << converterVersion;
		if (argc >= 2)
		{
			Log(LogLevel::Info) << "CK3ToEU5 takes no parameters.";
			Log(LogLevel::Info) << "It uses configuration.txt, configured manually or by the frontend.";
		}
		convertCK3ToEU5(converterVersion);
		return 0;
	}

	catch (const std::exception& e)
	{
		Log(LogLevel::Error) << e.what();
		return -1;
	}
}