#pragma once
#include "selectionbar_fixture.h"
#include <array>
#include <cstdio>
#include <string>

namespace hudselection {
using U=std::uint32_t;
constexpr U Nav=60,Right=61,Target=62,LeftPC=68,RightPC=69,Button=70,Picture=80,Number=90,ControlCount=100;
constexpr const char* actions[]{"SelScrollLeft","SelScrollRight","SelUnitButton","ShowToolTipSel","HideToolTipSel"};
inline void Verify(bool ok) { if (!ok) std::abort(); }
inline std::string Name(U i) {
    constexpr const char* parts[]{"unsel","sel","sel_abil","abil_minimized","abil","abil_button",
                                  "icon_sel","icon","count_sel","count"};
    if (i>=Number) return "selectbar_countslot"+std::to_string(i-Number+1);
    if (i>=Picture) return "selectbar_unit"+std::to_string(i-Picture+1);
    if (i>=Button) return "selectbar_slot"+std::to_string(i-Button+1);
    if (i==LeftPC) return "selectbar_leftarrow";
    if (i==RightPC) return "selectbar_rightarrow";
    if (i==Nav) return "g_nav_buttons";
    if (i==Right) return "nav_right";
    if (i>=Target) return "selectbar_slot_"+std::to_string(i-Target+1);
    return std::to_string(i/10+1)+"_"+parts[i%10];
}
inline std::string Icon(U n) { return "/commands/"+std::to_string(n)+".dds"; }
inline int L(U i) {
    if (i==Right) return 344;
    return 12+int(i>=Target?i-Target:i/10)*58;
}
inline int R(U i) { return L(i)+(i==Right?28:48); }
struct Trial {
    U n;
    bool Controller() const { return n%9!=6; }
    bool Hidden() const { return n%17==2; }
    bool Visible() const { return n%2; }
    bool Active() const { return n%4<2; }
    bool Attach() const { return n%3==0; }
    U Count() const { return n%13==1?0:1+n%24; }
    U Ordinal(U j) const {
        if (n%10==4) return 1;
        if (n%10==7) return 1+j%3;
        return (j*7+n)%16;
    }
    U Command(U j) const {
        if (n%13==2 || (j+n)%5==0) return 0x80000000u;
        return n%3==0?2:1+((n+j)%11);
    }
    const char* Ability(U j) const {
        return n%5==1 || (n+j)%4==2?"an_ability_with_a_heap_string":"a";
    }
};
inline void Image(const std::string& name) {
    auto p=name.rfind('/');
    std::printf(":%s",name.substr(p==std::string::npos?0:p+1).c_str());
}
template<class T> void Exercise(T& api,Trial t) {
    std::printf("%u ",t.n);
    api.Begin();
    api.Report();
    if (t.Controller()) {
        api.Refresh();
        api.Report();
        api.Start();
        for (U i=0;i<t.n%13;++i) api.Move(true);
        for (U i=0;i<t.n%4;++i) api.Move(false);
        api.Report();
        if (t.n%3==1) { api.Refresh();api.Report(); }
        api.Hover();
        api.Finish();
        api.Report();
    }
    else {
        api.Refresh();
        api.PC();
    }
    api.End();
    std::puts("");
}
} // namespace hudselection
