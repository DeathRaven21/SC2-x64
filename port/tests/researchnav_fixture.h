#pragma once
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <cstdlib>

namespace researchnav {
using U=std::uint32_t;
constexpr int dx[]={0,40,0,-40,0},dy[]={0,0,40,0,-40};
inline bool success;
inline bool Buy(const char* name) { std::printf("buy:%s ",name);return success; }
inline void Sound(const char* name) { std::printf("cue:%s ",name); }
inline void Tab(U index) { std::printf("tab%u ",index); }
inline void Direction(int index) { std::printf("focus%d ",index); }
inline void Next() { std::printf("+ "); }
inline void Previous() { std::printf("- "); }
inline void Rebuild() { std::printf("rebuild "); }
inline void Tooltip() { std::printf("tip "); }
inline void Pause() { std::printf("pause "); }
inline void Close() { std::printf("close "); }
template<class T> int Run(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):256;
    for (int i=0;i<n;++i) {
        success=i&1;
        std::printf("%d ",i);
        T t(i);
        t.State();
        for (auto key:{0,1,2}) {
            std::printf("%d ",t.Faction(false,key));
            std::printf("%d ",t.Faction(true,key));
        }
        for (int axis:{0,1,2,3,4}) {
            for (int value:{-32768,-7850,-7849,0,7849,7850,32767}) {
                std::printf("%d ",t.Analog(axis,value,0,0));
                std::printf("%d ",t.Analog(axis,0,value,0));
            }
        }
        for (int amount:{49,50,200,201,255,50,201,49,201}) {
            for (int axis:{3,4}) std::printf("%d ",t.Analog(axis,0,0,amount));
            t.State();
        }
        for (int button:{0,2,3,4,6,7,14})
            for (int type:{13,16}) std::printf("%d ",t.Button(type,button));
        t.State();
        t.Tick();
        t.State();
        t.Mark(i%7+1);
        t.State();
        t.Tick();
        t.State();
        t.Tick();
        t.State();
        std::puts("");
    }
    return 0;
}
} // namespace researchnav
