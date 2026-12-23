#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <string>

namespace gamewindows {
using U=std::uint32_t;
inline U trial;
inline int width,height,idle;
inline bool blank;
inline void Check(bool value,int line=__builtin_LINE()) {
    if (!value) { std::fprintf(stderr,"game windows %u line %d\n",trial,line);std::abort(); }
}
inline const char* Title() { return trial&512?"A very long application title":"Window"; }
inline bool Full() { return trial&1; }
inline bool Dual() { return trial&2; }
inline bool SecondFull() { return trial&4; }
inline bool Max() { return trial&8; }
inline bool Splash() { return trial&16; }
inline bool Preserve() { return trial&32; }
inline bool Fail() { return trial&64; }
inline bool Input() { return trial&128; }
inline bool Round() { return trial&256; }
inline int X() { return int(trial%117)-31; }
inline int Y() { return int(trial%91)-44; }
inline int W() { return 800+int(trial%395); }
inline int H() { return 600+int(trial%252); }
inline void Created(U index,const char* title,int x,int y,int w,int h,int style) {
    Check(!std::strcmp(Title(),title));
    if (!index) { width=w;height=h; }
    std::printf(" C%u(%d,%d,%d,%d,%x)",index,x,y,w,h,U(style));
}
inline void Maximize(bool on) {
    Check(on);width=1776;height=1000;
    std::printf(" Max");
}
inline void SetSize(int w,int h) {
    std::printf(" Set(%d,%d)",w,h);
    width=w+int(Round());height=h-3*int(Round());
}
inline void Size(int& w,int& h) {
    std::printf(" Get(%d,%d)",width,height);
    w=width;h=height;
}
inline void Show(U index,bool visible) { std::printf(" Show%u.%d",index,int(visible)); }
inline void Dismiss() { std::printf(" Dismiss"); }
inline void View(int w,int h) { std::printf(" View(%d,%d)",w,h); }
inline void BeginPaint() { std::printf(" Paint"); }
inline void Brush(bool black) { std::putchar(black?'B':'N'); }
inline void Rectangle(int x,int y,int w,int h) { Check(!x && !y);std::printf("(%d,%d)",w,h); }
inline void Blank(bool value) { blank=value;std::printf(" Blank%d",int(value)); }
inline void Device(bool requested,U count) { std::printf(" Device%d.%u",int(requested),count); }
inline void Head(U w,U h,U hz,std::uintptr_t focus,std::uintptr_t window) {
    std::printf(" [%u,%u,%u,%x,%x]",w,h,hz,U(focus),U(window));
}
inline void Initialize() { std::printf(" Init"); }
inline void Focus() { std::printf(" Focus"); }
inline void Log() { std::printf(" Log"); }
inline void Attach(U index) { std::printf(" Input%u",index); }
inline void Destroy(U index) { std::printf(" Drop%u",index); }
inline bool Idle() { std::printf(" Idle");return idle-->0; }
inline void State(bool success,bool primary,bool secondary,bool view) {
    std::printf(" %d%d%d%d%d\n",int(success),int(primary),int(secondary),int(view),int(blank));
}
template<class T> int Run(int argc,char** argv) {
    T target;
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (trial=0;trial<count;++trial) {
        std::printf("%u",trial);
        blank=false;idle=int(trial%4);
        const char* args[]{"app",Preserve()?"/splash":"/x",trial&1024?"/novalidate":"/other"};
        target.Create(3,args);
    }
    return 0;
}
} // namespace gamewindows
