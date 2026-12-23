#pragma once
#include "Console.h"
#include "gpg/RType.h"

namespace Moho {
class GameApplicationTrace;
class RRuleGameRules;
struct SimConsoleContext;

class GameApplicationConsole {
public:
    explicit GameApplicationConsole(Console&);
    SimConsoleContext* view=nullptr;
    const RRuleGameRules* rules=nullptr;
    GameApplicationTrace* trace=nullptr;
    std::function<void(const gpg::RRef&,const char*)> edit;
    // The host owns the Lua tools window. Opening it requires a user VM.
    std::function<bool()> userState;
    std::function<void()> showLuaWindow;
    void FindUnit(const ConsoleArgs&) const;                                   // 0xca1ea0
    void CreateEntityDialog() const;                                           // 0xca21c0
private:
    CConFunc findUnit,timestamp,entityDialog,luaWindow,startLog,stopLog;
};
} // namespace Moho
