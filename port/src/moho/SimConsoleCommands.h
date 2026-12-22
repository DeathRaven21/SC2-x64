#pragma once
#include "Console.h"
#include "ScopedWeakPtr.h"
#include "SimDriver.h"
#include "UserEntity.h"
#include <memory>

namespace Moho {
class UserWorldInput;
class AppWindowServices;
class UserFrameReceiver;

// The owner of the UI session updates these fields on the console thread.
struct SimConsoleContext {
    ISTIDriver* session=nullptr;
    lua_State* lua=nullptr;
    unsigned army=~0u;                                                         // +0x4c0
    std::map<unsigned,ScopedWeakPtr<UserEntity>> selected;                      // +0x4cc
    gpg::Vector3 cursor{};                                                     // +0x510
    UserWorldInput* world=nullptr;                                            // active player view
    float pointerX=0,pointerY=0;                                              // +0x528,+0x52c
    UserFrameReceiver* frames=nullptr;                                        // transforms and interpolation clock
    AppWindowServices* windows=nullptr;                                       // host clipboard service
};

class SimConsoleCommands {
public:
    explicit SimConsoleCommands(Console&);
    static SimConsoleCommands& Get();
    SimConsoleContext context;
private:
    void Submit(const ConsoleArgs&);                                           // 0xa83d60
    CConFunc mSubmit;
    std::vector<std::unique_ptr<CConAlias>> mAliases;
};
} // namespace Moho
