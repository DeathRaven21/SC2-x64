#pragma once
#include "ConsoleVariables.h"
#include "ResourceManager.h"

namespace Moho {

class ResourceCommands {
    template<class T> static CConFunc Bind(Console& console,const char* name,const char* help,
                                           std::atomic<T>& setting) {
        return CConFunc(console,name,help,[name,&setting](const ConsoleArgs& args) {
            T value=setting.load();
            TConVar<T>::ApplyArgs(name,value,args);
            setting.store(value);
        });
    }
    CConFunc mSpam,mPrefetch,mActivityDelay,mAfterDelay;
public:
    explicit ResourceCommands(Console& console,ResourceSettings& settings=ResourceSettings::Get())
        : mSpam(Bind(console,"res_SpewLoadSpam",                              // 0x1065690
                     "If true, spew spam with each resource load.",settings.spewLoadSpam)),
          mPrefetch(Bind(console,"res_EnablePrefetching",                     // 0x10656d0
                         "If true, enable prefetching.",settings.enablePrefetching)),
          mActivityDelay(Bind(console,"res_PrefetcherActivityDelay",          // 0x1065710
                              "Number of seconds to delay prefetching after there is foreground disk activity.",
                              settings.activityDelay)),
          mAfterDelay(Bind(console,"res_AfterPrefetchDelay",                  // 0x1065750
                           "Number of milliseconds to nap after prefetching something.  "
                           "So the prefetcher thread doesn't bog us down too much.",settings.afterPrefetchDelay)) {}
};

} // namespace Moho
