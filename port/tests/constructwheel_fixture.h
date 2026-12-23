#pragma once
#include "hovercost_fixture.h"

namespace worldselect {
enum WheelId : unsigned { Item=0,Label=8,Progress=16,XButton=24,XLabel,Group,Mass,Energy,Time,Size };
inline std::string WheelKey(U i) {
    constexpr const char* others[]{"x_button","label_x_button","construction_item_radial",
                                   "label_mass_cost","label_energy_cost","label_time_cost"};
    if (i>=XButton) return others[i-XButton];
    return (i<Label?"item_":i<Progress?"label_queue_":"status_build_")+std::to_string(i%8+1);
}
inline std::string WheelRecords() {
    return BarRecords()+"RegisterUnitBlueprint{BlueprintId='pod',Categories={'ESCAPEPOD'}}\n";
}
struct WheelPlan {
    U n;
    Plan Setup() const {
        auto p=Tray(n);
        p.units[0].category=n%29==1 ? 16 : 1;
        return p;
    }
    U Size() const { return n%21; }
    U Blueprint(U i) const { return (i*3+n/2)%8; }
    U Type(U i) const { return (i+n)%9==4 ? 2 : 9+(i&1); }
    U Amount(U i) const { return (n*7+i)%5; }
    U Product(U i) const { return (n%7 ? i : i%3); }
    bool Filled(U i) const { return (n+i)%7!=4; }
    bool Current() const { return n%41!=6; }
    bool Alternate() const { return (n/4)%2; }
    bool Focus() const { return n%13!=3; }
    bool Present(U i) const { return i<8 || n%35!=i; }
    bool Hovered() const { return n%4!=1; }
    int Selected() const { return int((n/3)%10)-1; }
    float Percent() const { return (int(n%17)-3)*.1f; }
    float CostMass(U i) const { return float((i*19+n)%258)+.25f; }
    float CostEnergy(U i) const { return float((i*37+n)%181)+.125f; }
};
inline U Color(const char* key) {
    if (!std::strcmp(key,"label_disabled_white")) return 0x70112233;
    if (!std::strcmp(key,"label_enabled_white")) return 0xfe123456;
    if (!std::strcmp(key,"build_need_resources")) return warning;
    std::abort();
}
inline void Cell(const char* label,U color,U progress) {
    std::printf(" [%s|%x|%x]",label,color,progress);
}
inline void Button(bool enabled,U alpha,U color) {
    std::printf(" x%u:%x:%x",enabled,alpha,color);
}
} // namespace worldselect
