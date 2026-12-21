#pragma once
#include "StatValues.h"
#include "gpg/Stream.h"
#include <ctime>
#include <memory>

namespace Moho {

struct PerformanceLogIO {
    std::time_t (*now)() = nullptr;
    std::unique_ptr<gpg::Stream> (*open)(const char* path) = nullptr;
};

void BeginLoggingStats(EngineStats&, const char* filename);
void LogStatFrame(EngineStats&);
void PulseStatFrame(EngineStats&);
float EndLoggingStats(EngineStats&, const PerformanceLogIO& = {});
void LogStatTree(const StatItem&, unsigned depth = 0, void (*line)(const char*) = nullptr);

} // namespace Moho
