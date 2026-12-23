#include "HudAbilityCommand.h"
#include "HudAbilityOrder.h"
#include "GameRules.h"
#include "ResourceId.h"
#include "UserOrder.h"

namespace Moho::ui {
HudAbilityCommand::HudAbilityCommand(Console& console,UserOrderContext* current)
    : orders(current),binding(console,"UICommandSpecAbil",
        "UICommandSpecAbil - Called on key bound request to activate an ability.",
        [this](const ConsoleArgs& args) { Execute(args); }) {}

void HudAbilityCommand::Execute(const ConsoleArgs& args) const {
    if (!orders || !orders->rules || args.size()<2) return;
    auto* bp=orders->rules->FindAbility(RResId(args[1].c_str()));
    if (bp) ActivateAbility(*orders,*bp);
}
} // namespace Moho::ui
