#pragma once
#include "mainmenu_fixture.h"

namespace skirmishpopup {
using mainmenu::U;
using mainmenu::Check;
enum Id { Row=0,Left=4,Right=8,Defaults=12,Tooltip,Group,Previous,Count };
inline std::string Name(U id) {
    if (id<Group && id>=Defaults) return id==Defaults?"g_defaults":"label_tooltip";
    if (id>=Group) return id==Group?"g_selection_group":"old focus";
    auto row=std::to_string(id%4+1);
    if (id<Left) return "selection0"+row;
    return "sel0"+row+(id<Right?"_arrow_l":"_arrow_r");
}
struct Trial {
    U i;
    U Mix() const { return i*2654435769u; }
    bool Controller() const { return i%23!=11; }
    bool Loaded() const { return i&1; }
    bool Active() const { return i&2; }
    bool Visible() const { return i&4; }
    bool InitialFocus() const { return i&8; }
    bool Added() const { return i&16; }
    bool Human() const { return i&32; }
    bool ControlVisible(U j) const { return !j || (Mix()>>(6+j))&1; }
    bool Has(U j) const { return j<Defaults || (Mix()>>(9+j))&1; }
    U InitialState(U j) const { return (Mix()>>(11+j))%3; }
    U Slot() const { return (i>>3)%8; }
    U Mode() const { return 1+(i%3); }
    U Index() const { return i%17+19; }
    U Key() const { return (Mix()>>17)%6; }
};
inline Trial trial{};
inline void Play(const char* name) { std::printf(" snd/%s",name); }
inline void Focus(U id) { std::printf(" focus%u",id); }
inline void Refresh(U id,U state) { std::printf(" set%u=%u",id,state); }
inline void Display(U mode,U player,bool added) { std::printf(" draw/%u/%u/%d",mode,player,int(added)); }
inline void RemoveSeat(U seat) { std::printf(" remove%u",seat); }
inline void Apply(U id,U seat,bool human) { std::printf(" apply/%u/%u/%d",id,seat,int(human)); }
inline void Cycle(bool reverse) { std::printf(" step%d",int(reverse)); }
inline void State(bool init,bool active,bool visible,U prior,U selected,U mask) {
    std::printf(" |%d%d%d/%u/%u/%x",int(init),int(active),int(visible),prior,selected,mask);
}
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        trial={i};
        std::printf("%u",i);
        T engine;
        if (trial.Loaded()) engine.Initialize();
        if (trial.Controller()) {
            engine.Open();
            engine.Dump();
            engine.Motion(12,1,7849,-7849,0,-20000);
            engine.Motion(12,2,17000,0,20000,0);
            engine.Motion(12,1,0,-7850,0,-20000);
            engine.Motion(12,1,-30000,0,-20000,0);
            engine.Motion(12,1,0,30000,0,20000);
            engine.Motion(12,1,25000,0,20000,0);
            engine.Select(U(i%4));
            engine.Dump();
            Check(!engine.Button(15,2));
            Check(engine.Button(16,trial.Key()));
            if (trial.Key()!=2 && trial.Key()!=3) {
                engine.CancelAdded();
                engine.Activate(false);
            }
            engine.Dump();
        } else {
            engine.Activate(true);
            engine.Dump();
        }
        engine.Shutdown();
        std::printf("\n");
    }
    return 0;
}
} // namespace skirmishpopup
