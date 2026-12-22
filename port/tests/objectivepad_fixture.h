#pragma once
#include "objectivedetail_fixture.h"

namespace objectivepad {
using namespace objectivepanel;
using objectivedetail::Goal;
using objectivedetail::Refresh;
inline constexpr int Heading=Popup,Summary=Labels,Details=Arrow,Nav=Close,Class=Title;
inline std::string ControlName(int i) {
    if (i==Heading) return "label_title";
    if (i==Summary) return "g_obj";
    if (i==Details) return "g_newobjs";
    if (i==Nav) return "rg_nav";
    if (i>=Button && i<Button+4) return "rb_obj_"+std::to_string(i-Button+1);
    if (i>=Image && i<Image+4) return "obj"+std::to_string(i-Image+1)+"_icon";
    if (i>=Class && i<Class+4) return "obj"+std::to_string(i-Class+1)+"_class";
    return names[i];
}
inline void Focused(int index) { std::printf(" F%d",index); }
inline void Checked(int index,bool value) { std::printf(" S%d:%u",index,value); }
inline void Gestures(bool value) { std::printf(" gestures%u",value); }
inline void Pause() { std::printf(" pause"); }
inline void Secondary(bool value) { std::printf(" secondary%u",value); }
inline void Flags(bool navigation,int selected,int count,bool visible,bool active,bool allowed,
                  int current,U mask,U enabled) {
    std::printf(" c%u:%d/%d/%u%u%u/%d/%x/%x",navigation,selected,count,visible,active,allowed,
                current,mask,enabled);
}

template<class Probe> int Exercise(int argc,char** argv) {
    U trials=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<trials;++i) {
        std::printf("%u",i);
        Probe p(i);
        p.Run(objectivedetail::layout);
        if (i%2) p.Run(Goal(i,0,3+int(i%4)));
        p.Initialize();
        p.Dump();
        for (int k=i%2;k<int(1+i%6);++k) p.Run(Goal(i,k,k?int((i+k)%7):3+int(i%4)));
        p.Dump();
        auto press=[&](int button,int type=16,bool source=true) {
            std::printf(" B%d",button);
            p.Dispatch(2,button,type,0,0,source);
            p.Dump();
        };
        auto analog=[&](int y,int axis=1) {
            std::printf(" Y%d",y);
            p.Dispatch(1,0,12,y,axis,true);
            p.Dump();
        };
        auto toggle=[&]() {
            std::printf(" switch");
            p.Dispatch(0,0,0,0,0,true);
            p.Dump();
        };
        press(9);
        p.Tick(.25f,false,false);
        toggle();
        press(0);
        press(5,13);
        press(8);
        press(9);
        press(9,16,false);
        analog(7849);
        analog(-7849);
        analog(7850);
        analog(-7850);
        analog(-31000,2);
        press(7);
        press(6);
        p.Run(Change(0,"progress","(0/2)"));
        p.Tick(.125f,false,false);
        p.Dump();
        press(5);
        toggle();
        p.Run(Change(0,"complete","complete"));
        p.Dump();
        press(7);
        p.Tick(.5f,i%7==3,i%9==2);
        press(i%2?1:3);
        toggle();
        p.Stop();
        std::puts("");
    }
    return 0;
}
} // namespace objectivepad