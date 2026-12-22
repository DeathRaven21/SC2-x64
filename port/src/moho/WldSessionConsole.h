#pragma once
#include "Console.h"

namespace Moho {
struct SimConsoleContext;

class WldSessionConsole {
public:
    WldSessionConsole(Console&,SimConsoleContext&);
private:
    void Adjust(int delta);
    void Submit(bool step);
    void Speed(const ConsoleArgs&);
    SimConsoleContext& mView;
    CConFunc mIncrease,mReset,mDecrease,mStep,mPause,mSpeed;
};

class WldViewCommands {
public:
    WldViewCommands(Console&,SimConsoleContext&);
private:
    CConFunc mSkip,mRestart,mAdvance;
};
} // namespace Moho
