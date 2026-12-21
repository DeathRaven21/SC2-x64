#pragma once
#include "Console.h"

namespace Moho {

enum class LogDiagnostic { Warn,Error,Assert,Crash,Throw };

struct LogCommands {
    using Handler=std::function<void(LogDiagnostic,const ConsoleArgs&)>;
    explicit LogCommands(Console&,Handler debug={});
private:
    CConFunc mLog,mWarn,mError,mAssert,mCrash,mThrow;
};

std::string JoinLogArgs(ConsoleArgs::const_iterator first,ConsoleArgs::const_iterator last,
                        const char* separator);                               // 0x4a1f10

} // namespace Moho
