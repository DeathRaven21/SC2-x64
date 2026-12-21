#include "LogConsole.h"
#include "gpg/Log.h"

namespace Moho {

std::string JoinLogArgs(ConsoleArgs::const_iterator first,ConsoleArgs::const_iterator last,
                        const char* separator) {
    if (first==last) return {};
    std::string result=*first++;
    for (;first!=last;++first) {
        result+=separator;
        result+=*first;
    }
    return result;
}

namespace {
void Log(const ConsoleArgs& args) {                                            // 0x4a1e10
    auto first=args.begin();
    if (first!=args.end()) ++first;
    auto text=JoinLogArgs(first,args.end()," ");
    gpg::LOG_Write(1,text.c_str());
}

// 0x4a1ec0..0x4a1f10 are deliberate breakpoint or fault instructions in
// the retail executable. Route those requests to an optional debug host.
CConFunc::Callback Diagnostic(LogCommands::Handler handler,LogDiagnostic event,const char* name) {
    return [handler,event,name](const ConsoleArgs& args) {
        if (handler) handler(event,args);
        else ConsolePrint("%s requires a debug handler.",name);
    };
}
} // namespace

LogCommands::LogCommands(Console& c,Handler debug)                             // 0x1064800..0x1064980
    : mLog(c,"Log","Log a string (for debugging purposes)",Log),
      mWarn(c,"Debug_Warn","Log a warning string (for debugging purposes)",
            Diagnostic(debug,LogDiagnostic::Warn,"Debug_Warn")),
      mError(c,"Debug_Error","Log an error string (for debugging purposes)",
             Diagnostic(debug,LogDiagnostic::Error,"Debug_Error")),
      mAssert(c,"Debug_Assert","Fail an assertion (for debugging purposes)",
              Diagnostic(debug,LogDiagnostic::Assert,"Debug_Assert")),
      mCrash(c,"Debug_Crash","Cause a crash (for debugging purposes)",
             Diagnostic(debug,LogDiagnostic::Crash,"Debug_Crash")),
      mThrow(c,"Debug_Throw","Throw a std::exception.",
             Diagnostic(debug,LogDiagnostic::Throw,"Debug_Throw")) {}

} // namespace Moho
