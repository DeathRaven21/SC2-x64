#pragma once
#include "listbox_fixture.h"
#include <array>
#include <string>

namespace hudtooltip {
using U=std::uint32_t;
using floats::Bits;
using Layout=std::array<U,7>;
inline U trial=0;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) {
        std::fprintf(stderr,"hudtooltip failure %u at %d\n",trial,line);
        std::abort();
    }
}
enum Slot { Background,Large,Build,Simple,Close,Button,Caption,Detail,Text,Title,Role,Mass,Energy,
            Time,MassIcon,EnergyIcon,TimeIcon,Count };
inline constexpr const char* names[]{"ttip_bg","ttip_large","ttip_build_simple","ttip_simple",
    "g_x_button","x_button","ttip_label","ttip_large_label","ttip_simple_label","ttip_build_simple_title",
    "ttip_build_simple_role","ttip_build_simple_mass","ttip_build_simple_energy","ttip_build_simple_time",
    "costicon_mass","costicon_energy","costicon_time"};
static_assert(std::size(names)==Count);
inline constexpr const char* localization="function LOC(s) return 'local_'..s end";
inline std::string events;
inline void Open(const char* alias,const char* path) {
    Check(!std::strcmp(alias,"hud_tip") && !std::strcmp(path,"hud_tip"));
    events+='L';
}
inline void Remove(const char* name) { Check(!std::strcmp(name,"hud_tip"));events+='R'; }
struct Trial {
    U i;
    bool Pad() const { return i%23==0; }
    bool Active() const { return i&1; }
    bool Visible() const { return i&2; }
    bool Wrap() const { return i&4; }
    bool Space() const { return i&8; }
    float Delta() const { return (int(i%87)-4)*.015625f; }
    std::string Content() const {
        const char* samples[]{"","go","hover    unit","longer string containing  multiple words",
            "upgrade\nshield","-1.5",u8"\u212b shell",u8"raw\u200btext","p\tr","mission cost"};
        return samples[i%std::size(samples)]+std::to_string(i);
    }
    Layout Rect(U index) const {
        U a=(i*7+index*3)%91-20,b=(i*13+index)%119-50;
        U w=37+(i+index*7)%102,h=12+(i/7)%50;
        if (index==Text) w=18+i%105;
        return {a,a+w,b,b+h,i+index,i*13+index,Bits(.125f*(1+index))};
    }
    U Color() const { return 0xff000000u|((i*799387u)&0xffffff); }
};
inline void Bounds(const Layout& r) {
    std::printf(" %d,%d,%d,%d.%u.%u.%x",int(r[0]),int(r[1]),int(r[2]),int(r[3]),r[4],r[5],r[6]);
}
inline void State(bool visible,bool requested,bool close,bool build,U mask,U fade,U opacity) {
    std::printf(" %x:%x:%x:%x",U(visible+requested*2+close*4+build*8),mask,fade,opacity);
}
inline void Cost(const std::string& text,U color) { std::printf(" [%s]%x",text.c_str(),color); }

template<class Driver> int Run(int argc,char** argv) {
    const U n=argc>1?U(std::atoi(argv[1])):4096;
    for (trial=0;trial<n;++trial) {
        Trial t{trial};
        events.clear();
        std::printf("%u",trial);
        Driver d(t);
        d.OpenTip();
        d.StateOf();
        d.Show(true,false);
        d.Update(t.Delta());
        d.StateOf();
        if (!t.Pad()) {
            d.Use(Background);
            d.Move(37,-2);
            d.Dump();
            d.Use(Large);
            d.Move(-13,int(t.i%47));
            d.Dump();
            d.Use(Simple);
            d.Assign(t.Content());
            d.Fit();
            d.Move(int(t.i%37)-18,int(t.i%17)-8);
            d.Dump();
            d.Use(Simple);
            d.Dump();
            d.Construction();
            d.Fit();
            d.Dump();
            d.Costs();
        }
        d.Update(1.25f);
        d.StateOf();
        d.Show(true,true);
        d.Update(.25f);
        d.StateOf();
        d.Show(true,false);
        d.Update(.5f);
        d.StateOf();
        d.CloseTip();
        d.StateOf();
        d.Shutdown();
        std::printf(" %s\n",events.c_str());
    }
    return 0;
}
} // namespace hudtooltip
