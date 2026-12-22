#pragma once
#include "mainmenu_fixture.h"
#include "float_fixture.h"

namespace optionsedit {
using mainmenu::U;
using mainmenu::Check;
constexpr char script[]=R"lua(
result=''
function update(v) result=result..' '..type(v)..':'..tostring(v) end
function LOC(v) return 'LOC('..v..')' end
)lua";
enum Widget { Row0,Row1,Row2,Row3,ArrowL0,ArrowR0,ArrowL1,ArrowR1,ArrowL2,ArrowR2,ArrowL3,ArrowR3,
              Flag,Bar,Number,Text,Lock,Tip,Owner,List,Count };
constexpr const char* names[]{"selection01","selection02","selection03","selection04",
    "sel01_arrow_l","sel01_arrow_r","sel02_arrow_l","sel02_arrow_r",
    "sel03_arrow_l","sel03_arrow_r","sel04_arrow_l","sel04_arrow_r","value01","sel02_statusbar",
    "value03","value04","value05","label_tooltip","lock_button","dropdown_listbox"};
constexpr const char* keys[]{"toggle","slider","level","text","lock_fullscreen_cursor_to_window","level"};
constexpr const char* groups[]{"ui","slider_settings_long","ui","ui","controls","ui"};
constexpr int types[]{0,1,1,2,0,1},count=6;
constexpr int steps[]{0,1,3,7,29};
constexpr auto tip="A tooltip with multiple words";
constexpr const char* labels[]{"First","Second","Third option text"};
constexpr const char* strings[]{"key one","key two","this is the third key"};
constexpr int numbers[]{7,-3,7};
constexpr const char* tips[]{"flag",tip,"","text","lock",""};
enum Action { Reset,Drop,Less,More,Release };
struct Trial {
    int i;
    bool Controller() const { return i&1; }
    bool Fullscreen() const { return i&2; }
    int Selected() const { return (i>>2)%4; }
    int Index(int j) const { return (i+j)%3; }
    int Number(int j) const { return (i*31+j*7)%121-33; }
    int Step() const { return steps[(i/4)%5]; }
    bool Pending(int j) const { return ((i+j*3)%5)<2; }
    int State(int j) const { return (i+2*j)%3; }
    int KeyCode() const { return i%5==4?2:1; }
};
inline Trial trial{};
inline void Cue(const char* name) { std::printf(" sound(%s)",name); }
inline void Refresh(int id) { std::printf(" refresh%d",id); }
inline std::string Lookup(const char* table,const char* key) {
    Check(!std::strcmp(table,"options"));
    return "tip("+std::string(key)+")";
}
inline void Field(int index,int number,bool changed,bool pending) {
    std::printf(" %d/%d:%d%d",index,number,int(changed),int(pending));
}
template<class Probe> int Run(int argc,char** argv) {
    int trials=argc>1?std::atoi(argv[1]):512;
    Probe probe;
    for (int i=0;i<trials;++i) {
        trial={i};
        probe.Start();
        probe.Display();
        probe.Dump();
        if (trial.Controller()) {
            probe.Select((trial.Selected()+1)%4);
            probe.Cycle(i/3%5,i%3==0);
        }
        probe.Mark(i%13==1?"not found":"level");
        probe.SelectNumber(i%3==0?-3:7,(i&4)!=0);
        probe.Dispatch(Drop,"",(i/3)%4-1);
        probe.Dispatch(Reset,groups[(i/2)%count],-1);
        probe.Dump();
        probe.Dispatch(Less,names[Bar],-1);
        probe.Dispatch(More,i%7==6?"absent":names[Bar],-1);
        probe.Drag(float(i%31)/30.f);
        probe.Dump();
        probe.Dispatch(Release,names[Bar],-1);
        probe.Dump();
        probe.Result();
        std::puts("");
    }
    return 0;
}
} // namespace optionsedit
