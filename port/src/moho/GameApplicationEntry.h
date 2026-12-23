#pragma once
#include "GameApplicationPlatform.h"
#include <array>
#include <cstdint>
#include <functional>
#include <memory>

namespace Moho {
class IWinApp;

// The launcher supplies the diagnostic sink. A reported fault is borrowed
// for the duration of this call and no exception pointer is retained.
struct GameApplicationReport {
    std::function<void(const char*)> comment;
    std::function<void(unsigned,const void*,unsigned)> write;
    void operator()(unsigned code,const void* fault) const;                      // 0xca2880
};

// PC launch services. Keep all window, thread, cache, file and platform
// operations in the owner, including registration of the fault callback.
struct GameApplicationEntry {
    using Mask=std::uintptr_t;
    using Word=GameApplicationPlatform::Word;
    GameApplicationPlatform platform;
    GameApplicationReport report;
    std::function<void(GameApplicationReport)> install;
    std::function<std::int64_t()> ticks;
    std::function<double(std::int64_t)> elapsed;
    std::function<void(const wchar_t*,const wchar_t*)> message;
    std::function<void()> textures,batches,models,animations;
    std::function<void()> disableThreadNames;
    std::function<void(const char*)> openTrace;
    std::function<Mask()> processMask;
    std::function<void(Mask)> setMask;
    std::function<void()> clearCache;
    std::function<void(Word,Word,Word*)> readKeys;
    std::function<std::unique_ptr<IWinApp>()> create;
    std::function<void(IWinApp&)> run;
    std::function<void(const char*)> log;

    int Run(const CommandLine&);                                                // 0xca2600
    int Start(const CommandLine&,bool hostReportsFaults);                       // 0xca2910
};
} // namespace Moho
