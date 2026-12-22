#pragma once
#include "mainmenu_fixture.h"
#include <array>

namespace skirmishmapui {
using mainmenu::U;
using mainmenu::Check;
constexpr const char* maps[]{"alpha","beta","large_test_map_identifier","skirmish_delta","unavailable"};
constexpr const char* titles[]{"A First","B A second map title","C Last","D Special","E Other"};
constexpr int packs[]{0,2,0,0,9};
constexpr int counts[]{3,2,4,2,1};
constexpr int xs[]{8,480,243,288},zs[]{16,224,122,180};
inline std::string Stem(int index) { return std::string("/maps/")+maps[index]+"/"+maps[index]; }
constexpr const char* controls[]{"label_map","set1_label","mapshot","startpos","g_mapsel_dropdown",
    "lb_mapsel_dropdown","topdown1_posbg","topdown2_posbg","topdown3_posbg","topdown4_posbg",
    "topdown5_posbg","topdown6_posbg","topdown7_posbg","topdown8_posbg"};
enum { Label,ControllerLabel,Shot,Positions,Group,List,First,Count=First+8 };
struct Trial {
    U i;
    U Mix() const { return i*2654435769u; }
    bool Controller() const { return i&1; }
    bool Host() const { return i&2; }
    bool Multiplayer() const { return i&4; }
    bool Valid() const { return i%13!=5; }
    bool Has(U j) const {
        if (j==Positions) return true;
        return !(Mix()&16) || !(Mix()&(1u<<(6+j)));
    }
    bool Visible(U j) const { return (Mix()>>(2+j))&1; }
    bool Pack(int id) const { return id==2 && (i&8); }
    int Initial() const { return int(i/16%4); }
    int Selection() const { return int(i/64%7)-2; }
    bool Ready(U index) const { return (Mix()>>(24+index))&1; }
    const char* Spawn() const {
        constexpr const char* values[]{"fixed","random","RaNDoMStart","other"};
        return values[(Mix()>>20)&3];
    }
    const char* SessionMap() const {
        constexpr const char* values[]{"ALPHA","beta","large_test_map_identifier","skirmish_delta",
                                        "UNAVAILABLE","unknown",""};
        return values[i/448%7];
    }
    std::array<int,4> Rect(int j) const {
        if (j==Positions) return {int(i%23)-16,-5,281+int(i%31),155};
        return {j,j+1,j+20+int(i%3),j+31+int(i%4)};
    }
};
inline Trial trial{};
inline std::string Loc(const char* table,const char* key) {
    return std::string(table)+"/"+key+" ";
}
inline void Submitted(const char* id,const char* scenario,U player,U ready) {
    std::printf(" send(%s,%s,%u,%u)",id,scenario,player,ready);
}
inline void Item(const char* title) { std::printf(" +%s",title); }
inline void State(const char* selected,const char* cached,U mask,const std::string* values) {
    std::printf(" [%s|%s|%x",selected?selected:"-",cached,mask);
    for (int i=0;i<4;++i) std::printf("|%s",values[i].c_str());
    std::printf("]");
}
inline void Rect(int x0,int y0,int x1,int y1) { std::printf(" %d,%d,%d,%d",x0,y0,x1,y1); }
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        trial={i};
        std::printf("%u",i);
        T engine;
        engine.ListMaps();
        engine.Display();
        engine.Dump();
        engine.Resize();
        engine.Dump();
        engine.Cycle(true);
        engine.Dump();
        engine.Cycle(false);
        engine.Dump();
        if (trial.Valid()) {
            engine.Apply();
            engine.Select(trial.Selection());
            engine.Dump();
        }
        engine.Sync();
        engine.Dump();
        engine.Locked();
        engine.Dump();
        std::printf("\n");
    }
    return 0;
}
} // namespace skirmishmapui
