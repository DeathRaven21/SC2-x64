#pragma once
#include "Console.h"
#include "UnitCommand.h"

namespace Moho {
struct SimConsoleContext;

class UserOrderConsole {
public:
    UserOrderConsole(Console&,SimConsoleContext&);
private:
    bool Active() const;
    void Issue(EUnitCommandType,bool clear,bool reselect=false);
    void IssueCommand(const ConsoleArgs&);
    void StartMode(const ConsoleArgs&);
    void Template(bool generate);
    void Teleport();
    void ProcessInfoPair(const ConsoleArgs&);
    SimConsoleContext& mView;
    CConFunc mIssue,mMode,mKill,mDestroy,mGenerate,mClear,mTeleport,mInfo;
};
} // namespace Moho
