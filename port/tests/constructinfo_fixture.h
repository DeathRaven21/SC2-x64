#pragma once
#include "hovercost_fixture.h"

namespace worldselect {
constexpr const char* infoNames[]{
    "item_1","item_2","item_3","item_4","item_5","item_6","item_7","item_8",
    "label_unit_name","label_unit_descript","infopane_main",
    "label_mass_cost","label_energy_cost","label_time_cost",
    "label_health_val","label_dps_val","label_movespeed_val","label_weaprange_val"
};
struct InfoPlan : TipCase {
    U seed;
    explicit InfoPlan(U n):TipCase(n),seed(n) {}
    U Slot() const { return seed%8; }
    U Count() const { return (seed/3)%6; }
    bool Disabled(U i) const { return (seed>>(i+2))&1; }
    float Damage(U i) const { return (int((seed*19+i*21)%297)-20)*.25f; }
    float Range(U i) const { return (int((seed*29+i*13)%112)-9)*.5f; }
    float Health() const { return float(seed*7%9111)*.25f; }
    float Speed() const { return float(seed%203)*.125f; }
    bool Focus() const { return seed%19!=1; }
    bool Current() const { return seed%17!=2; }
    bool Filled() const { return seed%23!=3; }
    bool Present(U i) const { return (seed/7)%21!=i; }
};
inline void InfoState(U result,bool active,bool visible) {
    std::printf("|%u%u%u ",result,active,visible);
}
inline void InfoLabel(const char* text,U color) { std::printf("%s:%x ",text,color); }
inline U Warning(const char* key) {
    if (std::strcmp(key,"build_need_resources")) std::abort();
    return warning;
}
} // namespace worldselect
