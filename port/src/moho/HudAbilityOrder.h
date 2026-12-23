#pragma once
#include <string>

namespace Moho {
class RAbilityBlueprint;
class UserOrderContext;

namespace ui {
// The behavior string is taken from UIOrdersTable when loading the scene.
void ActivateOrder(UserOrderContext&,const std::string& name,
                   const std::string& behavior);                               // 0xbc69f0

// A present behavior field, including the empty string, selects the target
// path unless its value explicitly requests a momentary command.
void ActivateOrderMask(UserOrderContext&,unsigned command,const std::string& behavior);

// Fixed PC command callbacks consume every button event. Only the
// primary button starts an order or sends the immediate Stop command.
bool CommandButton(UserOrderContext&,const std::string& action,int button);  // 0xbce530..0xbce95f

// PC CommandXtra on a button backed by an ability blueprint.
void ActivateAbility(UserOrderContext&,const RAbilityBlueprint&);              // 0xbccb70
// PC scene event 5. Only the primary pointer button executes an order.
bool CommandXtra(UserOrderContext&,int button,const RAbilityBlueprint*,
                 const std::string& name,const std::string& behavior);          // 0xbceb10
} // namespace ui
} // namespace Moho
