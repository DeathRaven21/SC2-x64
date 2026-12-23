#pragma once
#include "Console.h"

namespace Moho {
class UserOrderContext;

namespace ui {
// Console commands can run while the player is leaving a session.
class HudAbilityCommand {
public:
    HudAbilityCommand(Console&,UserOrderContext*);                              // 0x10906f0
    UserOrderContext* orders;
private:
    void Execute(const ConsoleArgs&) const;                                    // 0xbcf0b0
    CConFunc binding;                                                          // 0x10bfc20
};
} // namespace ui
} // namespace Moho
