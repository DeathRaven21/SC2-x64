#pragma once
#include "constructioncatalog_fixture.h"

namespace worldselect {
inline std::string BarRecords() {
    std::string records=std::string(trayRecords)+
        "RegisterUnitBlueprint{BlueprintId='airlift',Categories={'MOBILE','AIR','TRANSPORTATION'}}\n";
    for (int i=9;i<16;++i) records+="RegisterUnitBlueprint{BlueprintId='product"+
        std::to_string(i)+"',Categories={'UIBASICSORTCATEGORY','UIADVANCEDSORTCATEGORY'}}\n";
    return records;
}
inline U Layer(U n,U i) { return (i+n)%3 ? 0 : (n*19+i)%32; }
inline U Motion(U n,U i) { return (i+n)%11; }
inline U Allowed(U n) { return n%3 ? 65535 : n*113%65536; }
inline U StripOffset(U n) { return n%3 ? (n/3)%7 : 0; }
inline Plan Tray(U n) {
    Plan p(n);
    for (auto& u:p.units) {
        u.queued=true;
        u.selected=u.factory=u.dead=false;
        u.count=0;
    }
    p.units[0].category=n%9;
    p.units[0].selected=true;
    return p;
}
inline unsigned Product(U n,U i) { return (i/(1+n%3)+n)%8; }
inline unsigned Command(U n,U i) { return ((i+n)%7==0) ? 2 : 9+(i&1); }
inline int Number(U n,U i) {
    // Adjacent positive quantities can cross the signed display boundary.
    if (n%43==42 && i%3==0) return 0x7fffffff;
    return int((n+i*53)%57)+1;
}
inline float Price(U n,U i,U resource) { return ((n>>(i%5+resource))&1) ? 1.f : 0.f; }
} // namespace worldselect
