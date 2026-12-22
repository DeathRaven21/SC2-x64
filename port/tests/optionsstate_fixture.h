#pragma once
#include "mainmenu_fixture.h"

namespace optionsstate {
using mainmenu::Check;
using mainmenu::U;
enum Scene { Home,AV,Controls,Interface,Advanced,Layout,SceneCount };
enum Id { Focus,Selection,Bar,Other,Group,List,Count };
constexpr const char* names[]{"g_selection_group","selection01","a_long_slider_control_name","bar2","dropdown","list"};
struct Trial {
    U i;
    U Mix() const { return i*2654435769u; }
    bool Flag(U n) const { return (Mix()>>n)&1; }
    U Page() const { return 1+(i/3)%3; }
    const char* Key() const { return i%3==2?"missing":names[Bar+i%3]; }
    U Fraction() const {
        constexpr U samples[]{0u,0x3f800000u,0x3f7fffffu,0x3eaaaaabu,0xbf000000u,0x402acccdu,
                              0x00800000u,0x7fc00001u,0x7f800000u,0xff800000u};
        return samples[(i/9)%10];
    }
    int Minimum(U n) const { return n?int(Mix()):int(i)-1500; }
    int Maximum(U n) const { return n?int((1u+n)*Mix()+1):-12; }
    int Offset() const { return int(i%28)-3; }
    int Lines() const { return int(Mix()%141); }
};
inline Trial trial{};
inline void Metadata(bool restricted,bool home,bool advanced,bool group,bool list,int offset,int count) {
    std::printf(" %d%d%d%d%d/%d/%d",restricted,home,advanced,group,list,offset,count);
}
inline void State(bool active,int page,bool selected,bool bindings,U visible,bool nav,bool changed) {
    std::printf(" %d/%d/%d%d/%x/%d%d",active,page,selected,bindings,visible,nav,changed);
}
inline void Display() { std::printf(" display"); }
inline void Bindings() { std::printf(" bindings"); }
inline void Saved(bool all,bool apply) { std::printf(" save%d%d",all,apply); }
inline void Focused(bool available) { std::printf(" focus%d",available); }
inline void Sample(int number) { std::printf(" %d",number); }
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        trial={i};
        std::printf("%u",i);
        T probe;
        probe.Start();
        probe.Fields();
        probe.Page();
        probe.Dump();
        probe.Read();
        probe.BindingsPage();
        probe.Close(trial.Flag(18));
        probe.Dump();
        probe.Close(!trial.Flag(18));
        probe.Dump();
        std::putchar('\n');
    }
    return 0;
}
} // namespace optionsstate
