#pragma once
#include "mainmenu_fixture.h"
#include <array>

namespace optionscontroller {
using mainmenu::Check;
using mainmenu::U;
constexpr int rows=4;
constexpr const char* groups[]{"controls","sound","ui","video"};
inline std::string Name(int j) {
    return std::string(j<rows?"selection0":"value0")+std::to_string(j%rows+1);
}
struct Trial {
    int i;
    bool Corrupt() const { return i&1; }
    bool Confirm() const { return i&2; }
    bool Consume() const { return i&4; }
    bool File() const { return i&8; }
    int Selected() const { return i/16%rows; }
    bool Button(int row) const { return (row+i)%9!=5; }
    bool Visible(int row) const { return row==Selected() || (row+i)%11!=3; }
    int Index(int row) const { return (i+row)%3; }
    int Type() const { return i%11==4?13:16; }
    int Key() const { return 2+(i/11)%4; }
    const char* Argument() const {
        constexpr const char* args[]{"controls,ui","sound,video,controls","","video,,ui","absent","ui,ui"};
        return args[(i/13)%6];
    }
};
inline Trial trial{};
struct Motion { int x,y,dx,dy; };
constexpr Motion motion[]{
    {7849,0,30000,0},{0,-7849,0,-30000},{7850,0,28500,0},{-8000,0,-28500,0},
    {0,8000,0,26500},{0,-32768,0,-26500},{-12000,14000,0,27000},
    {30000,-8000,20000,0},{-8000,-8000,0,0},{1,8000,-24000,1000}
};
inline void Highlight(int row,int state) { std::printf(" h%d=%d",row,state); }
inline void Sound(const char* cue) { std::printf(" sound(%s)",cue); }
inline std::string Lookup(const char* table,const char* key) {
    auto r=std::string(table?table:"global")+"."+key;
    std::printf(" get(%s)",r.c_str());
    return r;
}
inline void Ask(const char* text,const char* yes,const char* no) { std::printf(" ask(%s,%s,%s)",text,yes,no); }
inline bool Press(int row) { std::printf(" press%d",row);return trial.Consume(); }
inline void Save() { std::printf(" save"); }
inline void Load() { std::printf(" load"); }
inline void Return(bool show) { std::printf(" scene%d",int(show)); }
inline void State(int row,bool page,bool top,bool navigation) {
    std::printf(" |%d:%d%d%d",row,int(page),int(top),int(navigation));
}
template<class Probe> int Run(int argc,char** argv) {
    int trials=argc>1?std::atoi(argv[1]):512;
    Probe probe;
    for (int i=0;i<trials;++i) {
        trial={i};
        probe.Start();
        for (int j=0;j<3;++j) {
            auto m=motion[(i+j*3)%std::size(motion)];
            Check(probe.Analog(m,i%17==3?13:12,i%19==1?2:1));
        }
        probe.Dump();
        std::printf(" handled%d",int(probe.Button()));
        probe.Dump();
        if (trial.Confirm()) probe.Confirm();
        probe.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace optionscontroller
