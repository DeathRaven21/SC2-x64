#pragma once
#include "scenemenu_fixture.h"
#include <array>

namespace scenebuiltin {
using scenemenu::Memory;
using scenemenu::Check;
using scenemenu::U;
using Bounds=std::array<float,4>;
inline U Bits(float f) { U m;std::memcpy(&m,&f,4);return m; }
inline float Real(U m) { float f;std::memcpy(&f,&m,4);return f; }
struct Case {
    U i;
    U Kind() const { return i%7<4?11:i%7==4?18:i%7==5?3:0; }
    int Axis() const { return int((i/3)%5)-2; }
    U Key() const { return i%4<2?1:i%4==2?0:0xffffffffu; }
    bool Custom() const { return (i/5)&1; }
    bool Target() const { return i%11!=1; }
    Bounds Limits(bool custom) const {
        constexpr U values[]={0,0x80000000u,0x42cf0000u,0xff800000u,0x7f866611u,
                              0xff832211u,0x80000001u,0xc2c70000u,0x7fc00000u,0x7f800000u};
        return {float(i),Real(values[(i/13+unsigned(custom))%10]),3,5};
    }
    const char* Anim() const { return i%3==1?"Missing":"mOvE"; }
    const char* Cue() const { return i%3==1?"missing":i%3==2?"":"event:/UI/Long menu cue"; }
};
inline bool Sound(const char* path) {
    std::printf(" sound[%s]",path);
    return path[0]=='e';
}
inline void Start() { std::printf(" start"); }
inline void Execute(const char* command) { std::printf(" execute[%s]",command); }
inline void Lines(bool custom,int axis,float value) {
    std::printf(" move%d/%d:%08x",int(custom),axis,Bits(value));
}
inline void Query(int axis) { std::printf(" query%d",axis); }
inline void Dump(unsigned state,U elapsed,U callback,int x,int y,bool visible) {
    std::printf(" %u,%08x,%u %d/%d/%d",state,elapsed,callback,x,y,int(visible));
}
template<class Probe> int Run(int argc,char** argv) {
    U trials=argc>1?U(std::atoi(argv[1])):512;
    (void)&uiscene::Generate;
    for (U n=0;n<trials;++n) {
        Case c{n};
        std::printf("%u",n);
        Probe p(c);
        p.Install();p.Install();
        for (float f:p.GetRange()) std::printf(" %08x",Bits(f));
        auto invoke=[&](const char* name,const char* arg) {
            bool result=p.Invoke(name,arg);
            std::printf(" %d",int(result));
        };
        invoke("PlaySound",c.Cue());
        invoke("ConsoleExecute","synthetic menu action");
        invoke("PlayAnimation",c.Anim());
        p.State();
        invoke("StopAnimation",n%5?"MOVE":"missing");
        invoke("ScrollUpButton","");
        invoke("ScrollDownButton","down");
        invoke("ScrollToTop","arg");
        invoke("ScrollToBottom","");
        invoke("ExpandMenuItem","menu");
        invoke("scrolltobottom","");
        p.State();
        std::puts("");
    }
    return 0;
}
} // namespace scenebuiltin