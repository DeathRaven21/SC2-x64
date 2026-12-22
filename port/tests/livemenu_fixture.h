#pragma once
#include "mainmenu_fixture.h"

namespace livemenu {
using mainmenu::U;
using mainmenu::Check;
enum Item { Rankings,Market,Wheel,Label,Source,Count };
constexpr const char* names[]{"b_rankings","b_marketplace","rs_menu_wheel","label_tooltip","another button"};
struct Case {
    U i;
    bool Controller() const { return i&1; }
    bool Visible() const { return i&2; }
    bool Active() const { return i&4; }
    bool Has(int j) const { return i&(8u<<j); }
    int Type() const { return int((i/128)%3==0?16:(i/128)%3==1?22:13); }
    int Button() const { return i%5?3:2; }
    const char* Arg() const { return i%3?"ignored key":"a long ignored callback argument"; }
};
inline Case trial{};
inline void Refresh(U item) { std::printf(" refresh%u",item); }
inline std::string Lookup(const char* table,const char* key) {
    return std::string(table)+"."+key;
}
inline void Back(const char* cue) { std::printf(" back[%s]",cue); }
inline void Status(bool active,bool visible,bool nav,U disabled,const std::string& label) {
    std::printf(" %d/%d/%d/%u[%s]",int(active),int(visible),int(nav),disabled,label.c_str());
}
template<class Probe> int Run(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):1024;
    Probe probe;
    for (int i=0;i<count;++i) {
        trial.i=U(i);
        probe.Start();
        probe.Status();
        probe.Activate(true);
        probe.Activate(true);
        if (trial.Controller()) for (U j=0;j<8;++j) {
            const bool value=probe.Dispatch(j);
            std::printf(" %u=%d",j,int(value));
        }
        probe.Status();
        probe.Activate(false);
        probe.Status();
        probe.Stop();
        std::puts("");
    }
    return 0;
}
} // namespace livemenu
