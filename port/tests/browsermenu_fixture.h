#pragma once
#include "mainmenu_fixture.h"
#include <array>
#include <cstring>
#include <string>

namespace browsermenu {
using mainmenu::U;
using mainmenu::Check;
constexpr unsigned count=13*7;
enum Widget : U { Bar=count,Password,Edit,NameArrow,MapArrow,PlayersArrow,TypeArrow,
                  Online,Connect,Cancel,Title,Friend,Game,Refresh,Search,Size };
constexpr const char* fields[]{"","_lock","_name","_map","_players","_gametype","_ping"};
constexpr const char* controls[]{"scrollbar","g_password","pwd_edit","sort_name_arrow","sort_map_arrow",
    "sort_players_arrow","sort_gametype_arrow","label_players_online","t_1_2","t_2_2","label_title",
    "title_friend","title_gamename","btn_refreshlist","tab_search"};
inline U trial;
inline bool Controller() { return trial%7==0; }
inline bool Visible() { return trial&1; }
inline bool Active() { return trial&2; }
inline bool Checked() { return trial&4; }
inline bool Include(U i) { return i>=count || trial%3==2 || (i+trial)%5!=2; }
inline std::string Name(U i) {
    if (i<count) return "row_"+std::to_string(i/7+1)+fields[i%7];
    return controls[i-count];
}
inline U Bits(float value) { U u;std::memcpy(&u,&value,4);return u; }
inline int Maximum() { return trial%13==0?0x7fffffff:int(trial*17%48); }
inline int FriendMaximum() { return int(trial*19%61); }
inline float Delta(U pass) {
    static const U samples[]{0,0x80000000,0x3f000000,0x3fc00000,0xc0200000,0xbe000000,0x41200000,
                            0x4effffff,0x4f000000,0x7fc0abcd,0xff800000,0x3dcccccd};
    U bits=samples[(trial+5*pass)%12];float v;std::memcpy(&v,&bits,4);return v;
}
inline std::string Localize(const char* table,const char* key) {
    return std::string(table?table:"global")+"."+key+(trial%3?"":" long localization");
}
inline void Label(const char* text) { std::printf(" [%s]",text); }
inline void Select(bool checked,bool notify) { std::printf(" toggle%d%d",checked,notify); }
inline void ScrollTo(int value) { std::printf(" s%d",value); }
inline void Range(float a,float b,float c,float d) {
    std::printf(" %x:%x:%x:%x",Bits(a),Bits(b),Bits(c),Bits(d));
}
inline void Flags(bool shown,bool online,bool a,bool b,bool c,bool selected) {
    std::printf(" %d%d%d%d%d%d",shown,online,a,b,c,selected);
}
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):128;
    for (trial=0;trial<n;++trial) {
        std::printf("%u",trial);
        Probe probe;
        probe.Initialize();
        if (!Controller()) {
            for (U j=0;j<5;++j) {
                probe.SetTab((trial+j)%4);
                probe.Scroll(j%3,Delta(j));
            }
        }
        probe.Shutdown();
        std::putchar('\n');
    }
    return 0;
}
} // namespace browsermenu