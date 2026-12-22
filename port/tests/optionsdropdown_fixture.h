#pragma once
#include "mainmenu_fixture.h"

namespace optionsdropdown {
using mainmenu::U;
using mainmenu::Check;
enum Widget { Group,List,Scroll,Normal,Advanced,Unused,Count };
constexpr const char* names[]{"g_dropdown","dropdown_listbox","dropdown_scrollbox","label_1",
                              "videoadv_long_title","unused"};
struct Trial {
    int i;
    int Width() const { return 240+(i%4)*90; }
    int Height() const { return 300+((i*5)%9)*70; }
    int Right(int j) const { return ((i*61+j*30)%710)-35; }
    int Bottom(int j) const { return (i*7+j*15)%(Height()+35); }
    int Choices(int j) const { return (i*11+5*j)%24; }
    float Font() const { return 11.5f+(i%6); }
    float Leading() const { return float(i%5)*.75f; }
};
inline Trial trial{};
inline std::string Item(int j,int n) {
    return std::string(n%4==3?"A longer choice name ":"row ")+std::to_string(j*100+n);
}
inline void State(int list,int label) { std::printf(" #%d/%d",list,label); }
inline void Box(int l,int t,int r,int b,bool visible,int index,int selected,unsigned first) {
    std::printf(" [%d,%d,%d,%d:%d/%d/%d/%u]",l,t,r,b,int(visible),index,selected,first);
}
template<class Probe> int Run(int argc,char** argv) {
    int trials=argc>1?std::atoi(argv[1]):512;
    Probe::Prepare();
    for (int i=0;i<trials;++i) {
        trial={i};
        Probe probe;
        int first=i%2?Normal:Advanced,second=i%2?Advanced:Normal;
        probe.Press(names[first],2);
        probe.Press(names[first],1);
        probe.Dump();
        probe.Press("not_in_any_scene",1);
        probe.Press(names[first],1);
        probe.Dump();
        probe.Press(names[second],1);
        probe.Dump();
        probe.Press(names[first],1);
        probe.Dump();
        probe.Press(names[Unused],1);
        probe.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace optionsdropdown
