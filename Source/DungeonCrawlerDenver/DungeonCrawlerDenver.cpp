#include "DungeonCrawlerDenver.h"
#include "Modules/ModuleManager.h"
#include "Session/DCCCrashReport.h"

/** The game module. Its one job at startup: notice whether the last run crashed (Session/DCCCrashReport). */
class FDungeonCrawlerDenverModule : public FDefaultGameModuleImpl
{
public:
	virtual void StartupModule() override
	{
		FDefaultGameModuleImpl::StartupModule();
		DCCCrashReport::Startup();
	}
};

IMPLEMENT_PRIMARY_GAME_MODULE(FDungeonCrawlerDenverModule, DungeonCrawlerDenver, "DungeonCrawlerDenver");
