#pragma once

namespace Moho {
class RAbilityBlueprint;
class UserOrderContext;

namespace ui {
// PC CommandXtra on a button backed by an ability blueprint.
void ActivateAbility(UserOrderContext&,const RAbilityBlueprint&);              // 0xbccb70
} // namespace ui
} // namespace Moho
