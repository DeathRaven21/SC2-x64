#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>

namespace hudtopsample {
using U=std::uint32_t;
enum Id { Clock,Voice,Pause,Info,Back,Map,Group,Energy,Mass,EnergyRate,MassRate,
          Cap,Idle,Obj,Research,Bar,Count };
constexpr const char* names[]{"label_clock","voicechat_bg","paused_bg","label_info","info_bg","map_image",
    "g_map","label_energy_val","label_mass_val","label_energy_rate","label_mass_rate",
    "label_unitcap_val","i_idle","i_objective","label_research_val","sb_research_bar"};
constexpr int width=255,height=143;
constexpr U unitsColor=0xffe04022,original=0x67452301;
struct Rect { int x0,y0,x1,y1; };
inline U Bits(float f) { U u;std::memcpy(&u,&f,4);return u; }
inline void Check(bool ok) { if (!ok) std::abort(); }

struct Trial {
    U n;
    bool Pad() const { return n%4==3; }
    bool Replay() const { return n%9==1; }
    bool HiddenMap() const { return n%11==6; }
    bool Unit() const { return n%7<4; }
    bool IdleFirst() const { return n%8==7; }
    bool Engineer() const { return (n/2)%5==2; }
    bool Factory() const { return (n/4)%5==1; }
    bool HasArmy() const { return n%23>2; }
    bool MissingArmy() const { return n%23==0; }
    U Present(U i) const {
        switch (i) {
        case Clock: case Energy: case Mass: case EnergyRate: case MassRate:
        case Cap: case Research: case Bar:
            return (n+3*i)%13!=4;
        default: return 1;
        }
    }
    int Tick(int step) const {
        constexpr int ticks[]{0,10,599,600,864000,48,35999,36000,995234,-1,-11,-36000,14409812,0x7fffff80};
        return ticks[n%14]+step;
    }
    float Fraction(int step) const {
        constexpr float values[]{0,.125f,.5f,.99f,1.f};
        return values[(n+step)%5];
    }
    Rect Area(int step) const {
        constexpr Rect bounds[]{{0,0,width,height},{7,8,111,112},{2,3,33,131},{0,5,243,37},
                                {123,99,124,114},{50,19,217,20},{3,11,4,12}};
        return bounds[(n+(step==2?3:0))%7];
    }
    Rect Frame() const {
        int x=int(n%51)-12,y=int(n%17)-5;
        return {x,y,x+87+int(n%31),y+101+int(n%53)};
    }
    float Value(U i,int step) const {
        constexpr float values[]{0,.5f,1.25f,99999.75f,100001.f,-15.25f,42.125f,8.75f,4.5f,
                                 200.f,100.f,0.25f,1.0625f,1005.5f,99.25f,-.5f,1.99f,97.999f};
        return values[(n+i*5+step*3)%18];
    }
    bool Message() const { return n%5!=2; }
    bool LongFade() const { return n%64==0; }
    const char* Notice() const { return n%2?"first ordinary notice":"alert"; }
};
inline void Print(U flags,const U* rect,const U* uv,U fill,const std::string* text,const U* colors) {
    std::printf("%x ",flags);
    for (U i=0;i<7;++i) std::printf("%x,",rect[i]);
    for (U i=0;i<4;++i) std::printf("%x,",uv[i]);
    std::printf("%x ",fill);
    for (U i:{Clock,Info,Energy,Mass,EnergyRate,MassRate,Cap,Idle,Obj,Research})
        std::printf("<%s,%x>",text[i].c_str(),colors[i]);
    std::puts("");
}
template<class T> int Run(int argc,char** argv) {
    T state;
    int n=argc>1?std::atoi(argv[1]):1024;
    for (int i=0;i<n;++i) {
        Trial plan{U(i)};
        std::printf("%u ",plan.n);
        state.Begin(plan);
        state.Advance(0,0);state.Inspect();
        state.Advance(1,plan.n%3==0?1022:1024);state.Inspect();
        state.Advance(2,1025);state.Inspect();
        if (plan.LongFade()) {
            for (int j=0;j<297;++j) state.Advance(3,0);
            state.Inspect();
            for (int j=0;j<3;++j) state.Advance(3,0);
            state.Inspect();
        }
        state.End();
    }
    return 0;
}
} // namespace hudtopsample
