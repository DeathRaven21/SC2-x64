#pragma once
#include "Console.h"

namespace Moho {
struct SimConsoleContext;

class UserDebugConsole {
public:
    UserDebugConsole(Console&,SimConsoleContext&);
private:
    void TogglePathDebugger();
    void CreateMenu();
    void CopySelection();
    void ExecutePaste();
    SimConsoleContext& mView;
    bool mPathOpen=false;                                                       // 0x18ca551
    CConFunc mPath,mMenu,mCopy,mPaste;
};
} // namespace Moho
