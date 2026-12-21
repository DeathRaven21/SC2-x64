#pragma once
#include "Console.h"

namespace Moho {

// The retail executable still registers both names. They print usage
// or an unavailable message and never contact a source control server.
class PerforceCommands {
public:
    explicit PerforceCommands(Console& c)
        : mEdit(c,"p4_Edit","Check out file(s) from perfoce",[](const ConsoleArgs& args) {
              // 0x531e20
              if (args.size()<2) ConsolePrint("usage: %s <filespec>",args.front().c_str());
              else ConsolePrint("No P4 support in this build.");
          }),
          mOpened(c,"p4_IsOpenedForEdit","Is the specified file opened for edit?",[](const ConsoleArgs& args) {
              // 0x531e80
              if (args.size()<2) ConsolePrint("usage: %s <filespec> [user]",args.front().c_str());
              else ConsolePrint("No P4 support in this build.");
          }) {}
private:
    CConFunc mEdit,mOpened;
};

} // namespace Moho
