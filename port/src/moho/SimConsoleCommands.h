#pragma once
#include "Console.h"
#include "ScopedWeakPtr.h"
#include "SimDriver.h"
#include "UserEntity.h"
#include <memory>

namespace Moho {
class UserWorldInput;

// The owner of the UI session updates these fields on the console thread.
struct SimConsoleContext {
    ISTIDriver* session=nullptr;
    lua_State* lua=nullptr;
    unsigned army=~0u;                                                         // +0x4c0
    std::map<unsigned,ScopedWeakPtr<UserEntity>> selected;                      // +0x4cc
    gpg::Vector3 cursor{};                                                     // +0x510
    UserWorldInput* world=nullptr;                                            // active player view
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
