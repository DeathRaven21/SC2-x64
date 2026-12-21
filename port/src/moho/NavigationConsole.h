#pragma once
#include "Console.h"

namespace Moho {
class NavigationManager;
void NAV_RegisterCommands();                                                  // 0x107eb50

// Bind the simulation that owns the console's current debug unit. The ID
// is resolved again at each command so removed agents are never dereferenced.
class NavigationDebugCommands {
public:
    explicit NavigationDebugCommands(Console&);
    static NavigationDebugCommands& Get();
    NavigationManager* manager=nullptr;                                        // [0x18ca52c]+0x930
    unsigned debugAgent=0;                                                    // manager +0x60
    bool logRequests=false;                                                   // 0x18ca66a
private:
    void Cushion(const ConsoleArgs&);                                         // 0x662790
    void GridSize(const ConsoleArgs&);                                        // 0x662820
    void DumpCosts(const ConsoleArgs&);                                       // 0x662940
    void DumpAgents();                                                        // 0x662b10
    void DumpMemory();                                                        // 0x662b30
    CConFunc mLog,mCushion,mGrid,mDynamic,mMerging,mCosts,mAgents,mMemory;
};
} // namespace Moho