#include "HudFire.h"
#include "UISceneButton.h"

namespace Moho::ui {
namespace {
void Send(UserOrderContext& orders,UserUnit& unit,EFireState state) {
    auto ref=gpg::REF_Make(&state);
    auto value=ref.mType->GetLexical(ref);
    orders.driver.UnitCommand(unit.mId,"SetFireState",value.c_str());
}
} // namespace

void HudFire::Icon::Include(const UserUnit& unit) {
    const auto& attrs=unit.mUnitVariable.mAttributes;
    if (unit.mDead || !(attrs.mCommandCaps&RULEUCC_RetaliateToggle)) return;
    if (state==3) state=int(attrs.mFireState);
    else if (state!=int(attrs.mFireState)) state=FIRESTATE_Mix;
}

void HudFire::Icon::Apply(Element& button) const {
    static constexpr const char* names[]={
        "/textures/ui/common/pc/10_7/ingame/orders_icons/firemode_mixed_",
        "/textures/ui/common/icons/orders/pc_firemode_return_",
        "/textures/ui/common/icons/orders/pc_firemode_hold_",
        "/textures/ui/common/icons/orders/pc_firemode_ground_"
    };
    if (state<FIRESTATE_Mix || state>FIRESTATE_HoldGround) return;
    std::string path=names[state+1];
    SetButtonTextures(button,(path+"u.dds").c_str(),(path+"w.dds").c_str(),
                      (path+"o.dds").c_str(),(path+"d.dds").c_str(),{},{});
}

void HudFire::Refresh(const UserSelection& members) const {
    if (auto* group=panel.Find("g_firemode")) group->SetVisible(false);
    Icon icon;
    for (auto& item:members)
        if (auto* unit=dynamic_cast<UserUnit*>(item.second.Get())) icon.Include(*unit);
    if (auto* button=panel.Find("orders_firemode")) icon.Apply(*button);
}

void HudFire::Set(UserOrderContext& orders,EFireState state) const {
    if (orders.view.selected.empty()) return;
    auto members=orders.Selected();
    // The explicit menu choice is sent to every selected unit. The cycle
    // action below instead checks the capability and advances each separately.
    for (auto& item:members)
        if (auto* unit=dynamic_cast<UserUnit*>(item.second.Get())) Send(orders,*unit,state);
    Refresh(members);
}

void HudFire::Cycle(UserOrderContext* orders) const {
    if (!orders) return;
    auto members=orders->Selected();
    bool issued=false;
    for (auto& item:members) {
        auto* unit=dynamic_cast<UserUnit*>(item.second.Get());
        if (!unit) continue;
        auto& attrs=unit->mUnitVariable.mAttributes;
        if (!(attrs.mCommandCaps&RULEUCC_RetaliateToggle)) continue;
        Send(*orders,*unit,EFireState(int(unsigned(attrs.mFireState)+1u)%3));
        issued=true;
    }
    if (issued) {
        if (auto* group=panel.Find("g_firemode")) group->SetVisible(false);
        Refresh(members);
    }
}
} // namespace Moho::ui
