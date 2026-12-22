#pragma once
#include "mainmenu_fixture.h"
#include <array>

namespace skirmishinput {
using mainmenu::U;
using mainmenu::Check;
enum Action { Cancel,Launch,Map,Chat,Back,Exclusions,GameType };
enum Item { Source,Other,Edit,MapList,FirstGroup,FirstArrow=FirstGroup+8,Count=FirstArrow+8*8 };
inline std::string Name(int item) {
    constexpr const char* base[]{"first","other","editbox_chat","lb_mapsel_dropdown",
        "g_name_dropdown","g_team_dropdown","left_g_color_dropdown","g_faction_dropdown",
        "g_gametype_dropdown","lb_option_view","g_mapsel_dropdown","independent"};
    if (item<FirstArrow) return base[item];
    constexpr const char* types[]{"team","color","faction","name"};
    int n=item-FirstArrow;
    return "p"+std::to_string(n/8+1)+"_"+types[n/2%4]+(n&1?"_uparrow":"_downarrow");
}
struct Trial {
    U i;
    U Mix() const { return i*2654435769u; }
    bool Multiplayer() const { return i&1; }
    bool Active() const { return i&2; }
    bool Observer(U j) const { return (Mix()>>(13+j))&1; }
    bool Seat(U j) const { return (Mix()>>(20+j))&1; }
    bool Has(int id) const { return id<2 || (Mix()+id*7223u)%11>0; }
    bool Visible(int id) const { return ((Mix()>>(id%29))^id)&1; }
    const char* Text() const {
        constexpr const char* words[]{"","hello","a much longer sentence than usual","%d %s"};
        return words[i/4%4];
    }
    const char* Argument() const { return i&16?"a fairly long argument":"1"; }
    int Key() const { constexpr int keys[]{1,13,0,2};return keys[i/32%4]; }
    int Type() const { return i&128?22:5; }
};
inline Trial trial{};
inline std::string Loc(const char* table,const char* key) { return std::string(table?table:"-")+"/"+key; }
inline void Dialog(const char* message,const char* ok,const char* cancel,bool pause) {
    std::printf(" dialog(%s,%s,%s,%d)",message,ok,cancel,int(pause));
}
inline void Sent(bool all,const char* line) { std::printf(" sent(%d,%s)",int(all),line); }
inline void Cleared() { std::printf(" clear"); }
inline void Start() { std::printf(" launch"); }
inline void ShowExclusions() { std::printf(" exclusions"); }
inline void Leave() { std::printf(" cancel"); }
inline void Main(bool show) { std::printf(" main%d",int(show)); }
using Mask=std::array<U,3>;
inline void Status(bool handled,U last,const Mask& mask,const char* text) {
    std::printf(" %d/%u/%08x%08x%08x[%s]",int(handled),last,mask[0],mask[1],mask[2],text);
}
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):2048;
    for (U i=0;i<count;++i) {
        trial={i};
        std::printf("%u",i);
        T engine;
        engine.Act(Cancel,1);
        engine.Act(Cancel,1);
        engine.Act(Cancel,trial.Key(),Other);
        for (Action a:{Launch,Map,Chat,Exclusions,GameType,Back}) engine.Act(a,trial.Key());
        std::printf("\n");
    }
    return 0;
}
} // namespace skirmishinput
