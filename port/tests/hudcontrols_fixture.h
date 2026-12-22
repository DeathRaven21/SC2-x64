#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace hudcontrols {
using U=std::uint32_t;
inline void Need(bool b) { if (!b) std::abort(); }
enum { Move,Attack,Patrol,Stop,Assist,Fire,Group,Tip,Label,First,Second,Count };
constexpr const char* names[Count]={
    "orders_move","orders_attack","orders_patrol","orders_stop","orders_assist","orders_firemode",
    "g_firemode","grp_command_ttip","label_order_tooltip","first","second"
};
struct Trial {
    U i;
    U Mask() const { return i<64?i:i*0x671fd45bu; }
    bool Present(int k) const { return k<6 || ((i/3)>>(k-6)&1)!=0; }
    bool State(int k) const { return (i+3*k)%5<2; }
    unsigned Button() const { return i%6<3?1:i%6==3?2:i%6==4?0:~0u; }
    const char* Argument() const {
        constexpr const char* keys[]{"return_fire","hold_ground","hold_fire","RETURN_FIRE","",
                                     "firemode_holdground","hold_fire ","return_fire_extra"};
        return keys[(i/5)%8];
    }
};
inline void Refresh(int i,bool e) { std::printf(" %d%d",i,int(e)); }
inline void Sent(U state) { std::printf(" send%u",state); }
inline std::string Localize(const char* group,const char* key) {
    Need(group && std::strcmp(group,"commands_menu")==0);
    return std::string("Localized-")+key;
}
inline void LabelText(const std::string& value) { std::printf(" [%s]",value.c_str()); }

template<class Test>
int Run(int argc,char** argv) {
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):1024;
    for (U i=0;i<n;++i) {
        Trial t{i};
        Test scene(t);
        std::printf("%u",i);
        scene.SetCommon(t.Mask());
        scene.Report();
        scene.Show(t.Argument());
        scene.Report();
        scene.Toggle(t.Button());
        scene.Report();
        scene.Choose(t.Button(),t.Argument());
        scene.Report();
        scene.Hide(i%2!=0);
        scene.Report();
        std::puts("");
    }
    return 0;
}
} // namespace hudcontrols
