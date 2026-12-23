#pragma once
#include "gamewindowmessages_fixture.h"

namespace displaycmd {
using namespace frameevents;
struct CommandName { const char* name;U init,shutdown; };
constexpr CommandName commands[]{
    {"SC_PrimaryAdapter",0x1094ac0,0x10c0e80},
    {"SC_SecondaryAdapter",0x1094af0,0x10c0e90},
    {"SC_AntiAliasingSamples",0x1094b20,0x10c0ea0},
    {"SC_CameraScaleLOD",0x1094b50,0x10c0eb0},
    {"SC_VerticalSync",0x1094b80,0x10c0ec0},
    {"SC_ToggleCursorClip",0x1094c70,0x10c0f10}
};
inline void Describe(const char* name,const char* help) { std::printf(" %s[%s]",name,help); }
inline void Style(U value) { std::printf(" style%x",value); }
inline void Maximize(bool value) { std::printf(" max%d",int(value)); }
inline void Topmost() { std::printf(" lower"); }
inline void Resize(int x,int y,int w,int h,U flags) {
    Check(x==-1 && y==-1 && w==-1 && h==-1 && flags==3);
    std::printf(" resize");
}
inline void Refresh(bool erase) { Check(erase);std::printf(" refresh"); }
inline void SaveSize(int w,int h) { std::printf(" client%d,%d",w,h); }
inline void Rect(U key) { std::printf(" rect%x",key); }
inline bool Stored() { return current.seed&2; }
inline int SavedWidth() { return 1200+int(current.seed%500); }
inline int SavedHeight() { return 775+int(current.seed%300); }
inline int MinWidth() { return 1024+int(current.seed%3); }
inline int MinHeight() { return 768+int(current.seed%2); }
inline auto Mode() {
    auto mode=current.Display();
    mode.heads.front().focusWindow=reinterpret_cast<void*>(0x77);
    return mode;
}
template<class T> void NewMode(const T& mode) {
    Reset(mode);
    std::printf(".%d",int(mode.heads.first->fullscreen));
}
inline void NewMode(const gpg::gal::DeviceContext& mode) {
    Reset(mode);
    std::printf(".%d",int(mode.heads.front().fullscreen));
}
template<class T> int Run(int argc,char** argv) {
    T target;
    constexpr const char* modes[]{"windowed","1280,800,60","overridden","3840,2160,165",
        "0,0,0","oops","-128,-1,144","1024,300","Windowed","1080,768,120,100",
        "1920,1080,0","windowed","1920,1200,60","001280,000720,000075"};
    constexpr const char* rates[]{"0","1","10","01","1x","-1","000000000000000000001","true"};
    constexpr const char* levels[]{"0","1","2","00","bad","1m","02"};
    for (auto c:commands) target.DescribeCommand(c);
    std::putchar('\n');
    U count=argc>1?unsigned(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        current={i*2654435761u};
        std::printf("%u",i);
        target.Begin();
        target.Execute("SC_PrimaryAdapter",modes[(i/3)%14],i%31);
        target.Execute("SC_VerticalSync",rates[(i/7)%8],i%23);
        target.Execute("SC_ToggleCursorClip",i&1?"0":"1",2+i%7);
        target.Execute("SC_CameraScaleLOD",levels[(i/5)%7],i%29);
        target.Execute("SC_AntiAliasingSamples",i%3?"64":"12345678901234567890",i%19);
        target.End();
        std::putchar('\n');
    }
    return 0;
}
} // namespace displaycmd
