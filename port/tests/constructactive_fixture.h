#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace constructactive {
using U=unsigned;
inline void Check(bool value) { if (!value) std::abort(); }
enum Field { Radial,Repeat,Pause,Rotate,Maximized,Minimized,Count };
constexpr const char* names[]{"construction_item_radial","repeat_check","pause_check",
                              "g_joy_rotate_mode","bg_maximized","bg_minimized"};
constexpr const char init[]=R"lua(
    screen={}
    resets=0
    function import(name)
        if name=='/lua/system/lazyvar.lua' then return {} end
        assert(name=='/lua/ui/game/buildmode.lua',name)
        return {ResetBuildMode=function() resets=resets+1 end}
    end
)lua";
struct Trial {
    U n;
    bool Pad() const { return n&1; }
    bool Extra() const { return !(n&2); }
    bool Secondary() const { return !(n&4); }
    bool WithRotate() const { return !(n&8); }
    bool Rotation() const { return n&16; }
    bool Visible() const { return n&32; }
    bool Active() const { return !(n&64); }
    bool Present() const { return !(n&128); }
    bool Background() const { return !(n&256); }
};
inline void Transition(unsigned panel,bool show) { std::printf(" p%u:%u",panel,unsigned(show)); }
inline void Focus(unsigned n) { std::printf(" f%u",n); }
inline void Gesture(bool value) { std::printf(" g%u",unsigned(value)); }
inline void Selection(bool allow,bool value) { std::printf(" s%u:%u",unsigned(allow),unsigned(value)); }
inline void Status(U a,U b,U c,U d,U e,U f,U g,U h,U i,U j,U k) {
    std::printf(" %u%u%u%u%u%u%u%u%u%u%u",a,b,c,d,e,f,g,h,i,j,k);
}
template<class Test> int Run(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    U limit=argc>1?U(std::atoi(argv[1])):512;
    for (U n=0;n<limit;++n) {
        std::printf("%u",n);
        Trial t{n};
        Test test(t);
        for (bool value:{false,true,false}) test.Map(value);
        test.Activate(false,false);
        test.Activate(true,false);
        test.Activate(true,false);
        test.Activate(true,true);
        test.Activate(true,false);
        test.Activate(false,false);
        test.Activate(false,false);
        test.Verify(t.Pad() || !t.Present()?0:2);
        std::puts("");
    }
    return 0;
}
} // namespace constructactive
