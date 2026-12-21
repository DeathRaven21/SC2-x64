#pragma once
#include "Console.h"
#include "PerformanceLog.h"
#include <array>

namespace Moho {

class ConsoleStats {
public:
    ConsoleStats(Console&,EngineStats&,PerformanceLogIO io={},void (*line)(const char*)=nullptr);
private:
    void Print(EngineStats&,void (*line)(const char*));
    std::array<StatItem*,9> mItems{}; // 0x18f78e8..0x18f7908
    std::uint64_t mGeneration=0;
    bool mInitialized=false;
    CConFunc mPrint,mClear,mBegin,mEnd;
};

} // namespace Moho
