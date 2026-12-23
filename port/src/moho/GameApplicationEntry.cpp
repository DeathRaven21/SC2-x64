#include "GameApplicationEntry.h"
#include "CommandLine.h"
#include "IWinApp.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include "gpg/Time.h"
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace Moho {
void GameApplicationReport::operator()(unsigned code,const void* fault) const {
    if (comment) {
        auto text=gpg::STR_Printf("Supreme Commander v%1.1f.%f\n",0.,1040.);
        comment(text.c_str());
    }
    if (write) write(code,fault,126);
}

int GameApplicationEntry::Run(const CommandLine& command) {
    gpg::time::Timer timer{ticks?ticks():gpg::time::GetTicks()};
    if (textures) textures();
    if (batches) batches();
    if (models) models();
    if (animations) animations();
    if (command.Find("/waitfordebugger") && message)
        message(L"Attach the debugger and click OK.",L"Waiting");
    if (command.Find("/aqtime") && disableThreadNames) disableThreadNames();
    std::vector<std::string> args;
    if (command.Find("/alloclog",1,&args) && openTrace) openTrace(args[0].c_str());
    if (command.Find("/singleproc") && processMask && setMask) {
        Mask available=processMask();
        if (available) setMask(available&-available);
    }
    if (command.Find("/purgecache") && clearCache) clearCache();

    if (readKeys) {
        readKeys(0x3a,sizeof(platform.sticky),platform.sticky.data());
        readKeys(0x34,sizeof(platform.toggle),platform.toggle.data());
        readKeys(0x32,sizeof(platform.filter),platform.filter.data());
    }
    platform.ApplyKeys(false);
    auto app=create();
    if (!app) throw std::runtime_error("Missing game launcher");
    try {
        run(*app);
    } catch (const std::runtime_error&) {                                      // 0xca27a4
        // The PC launcher consumes runtime_error from the loop only.
    }

    // 0xca27b3. The PC timer result is stored as a float before FISTP.
    float seconds=float(elapsed?elapsed(timer.mStart):timer.ElapsedSeconds());
    float rounded=std::nearbyint(seconds);
    int t=rounded>=-0x1p31f && rounded<0x1p31f?int(rounded):std::numeric_limits<int>::min();
    auto text=gpg::STR_Printf("Run time: %dh%02dm%02ds",t/3600,t%3600/60,t%60);
    if (log) log(text.c_str());
    else gpg::LOG_Printf("%s",text.c_str());
    platform.ApplyKeys(true);
    platform.ReturnToMediaCenter(command);
    return app->exitCode;
}

int GameApplicationEntry::Start(const CommandLine& command,bool hostReportsFaults) {
    if (hostReportsFaults) return Run(command);
    if (install) install(report);
    try {
        return Run(command);
    } catch (...) {                                                            // 0xca2965
        return -1;
    }
}
} // namespace Moho
