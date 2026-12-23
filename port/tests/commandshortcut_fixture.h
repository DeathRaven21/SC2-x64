#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace shortcut {
using U=unsigned;
constexpr const char* names[]={"l_up_icon","l_lf_icon","l_rt_icon","l_dn_icon",
                              "l_up_flash","l_lf_flash","l_rt_flash","l_dn_flash",
                              "label_abil_name","other_flash_back","other_icon"};
constexpr const char* keys[]={"RULEUCC_Patrol","RULEUCC_Reclaim","RULEUCC_Capture","RULEUCC_Attack"};
constexpr U masks[]={0x10,0x400000,0x80,4};
constexpr const char* script=R"lua(
function LOC(x) return 'localized/'..x end
orders={RULEUCC_Patrol={name="patrol"},RULEUCC_Reclaim={name="reclaim"},
        RULEUCC_Capture={name="capture"},RULEUCC_Attack={name="attack"},
        unnamed={},blank={name=""},other={name="a different command"}}
)lua";
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Trial {
    U i;
    U Slot() const { return i%4; }
    U Selection() const { return i/4%4; }
    const char* Order() const {
        switch (i/16%10) {
        case 0:return "unnamed";
        case 1:return "missing";
        case 2:return "blank";
        case 3:return "other";
        default:return keys[Slot()];
        }
    }
    U Caps(U unit) const {
        if (unit==0 && (i%23==7)) return 0x80000000u;
        U value=(i*1640531513u+unit*1013904223u)&0x7fffffffu;
        if (i%9==2 || i%9==7) value|=masks[Slot()];
        return value;
    }
    bool Active() const { return (i/9)&1; }
    bool Visible() const { return (i/5)&1; }
    bool Shown(U k) const { return (i*60533u>>(k%10))&1; }
    bool Enabled(U k) const { return (i*12011u>>(k%11))&1; }
    bool Fade() const { return i%7!=3; }
};
inline void Refresh(unsigned k,bool enabled) { std::printf(" R%u%d",k,int(enabled)); }
inline void ElementState(bool visible,bool enabled) { std::printf(" %d%d",int(visible),int(enabled)); }
inline void Show(bool active) { std::printf(" S%d",int(active)); }
inline void State(bool ready,bool visible,const std::string& text,bool fade) {
    std::printf(" %u:%u:%u:[%s]",ready,visible,fade,text.c_str());
}
template<class Player> int Run(int argc,char** argv) {
    Player h;
    U count=argc>1?U(std::atoi(argv[1])):1024;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        h.Test({i});
        std::puts("");
    }
    return 0;
}
} // namespace shortcut
