#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace commandscene {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr int N=54;
inline std::string Name(int i) {
    const char* pc[]={"grp_command_ttip","grp_cmd_res_ttip","label_mass_g2","label_energy_g2",
                      "label_nuke_g2","label_anti_nuke_g2","label_emp_g2","label_redirect_nuke_g2"};
    if (i<8) return pc[i];
    i-=8;
    if (i<24) {
        const char* dirs[]={"l_up","l_lf","l_rt","l_dn","r_up","r_lf","r_rt","r_dn"};
        const char* types[]={"_icon","_flash","_status"};
        return std::string(dirs[i/3])+types[i%3];
    }
    i-=24;
    if (i<6) {
        const char* counts[]={"up_countbg","up_countqueue","up_countval","lf_countbg",
                              "lf_countqueue","lf_countval"};
        return counts[i];
    }
    i-=6;
    const char* costs[]={"g_cost_0","cost_icon_0","cost_mass_val_0","cost_energy_val_0"};
    return costs[i%4]+std::to_string(i/4+1);
}
struct Trial {
    U n;
    bool Pad() const { return n&1; }
    bool Active(int j) const { return n&(2u<<(2*j)); }
    bool Visible(int j) const { return n&(4u<<(2*j)); }
    bool Present(int i) const { return (i>=4 && i<8) || (n*17+i*7)%11!=6; }
    bool Shown(int i) const { return ((i*71+n*59)%9)<6; }
    bool View() const { return n&32; }
    const char* Icon() const {
        const char* names[]={"stop","transport_ground",nullptr,"","fire_nuke","d","123456789012345",
                             "ABCDEFGHIJKLMNOPQRSTUV","defense","staging","move"};
        return names[(n/64)%11];
    }
    std::string Script() const {
        std::string entry=Icon()?std::string("{bitmapId='")+Icon()+"'}":"{}";
        return "local entries={"+entry+",{},{bitmapId='attack'}}\n"
            "local keys={keymapTooltipHotkeys={CommandMove='M'}}\n"
            "calls=''\nfunction import(path)\n"
            "if path=='/lua/ui/game/Commands/orderstable.lua' then calls=calls..'o' "
            "return {UIOrdersTable=entries} end\n"
            "assert(path=='/lua/keymap/defaultKeyMap.lua') calls=calls..'k' return keys end";
    }
    const char* Verify() const { return Pad()?"assert(calls=='o')":"assert(calls=='ok')"; }
};
inline void Opened(const char* alias,const char* file) { std::printf(" %s=%s",alias,file); }
inline void Removed(const char* alias) { std::printf(" ~%s",alias); }
inline void Registered(const char* name,U i) { std::printf(" +%u/%s",i,name); }
inline void Drop(const char* name) { std::printf(" -%s",name); }
inline void Control(U id) { std::printf(" %d",int(id)); }
inline void Prefetch(const char* file) { std::printf(" [%s]",file); }
template<class Machine> int Run(int argc,char** argv) {
    Machine engine;
    const unsigned count=argc>1?unsigned(std::atoi(argv[1])):2048;
    for (unsigned n=0;n<count;++n) {
        std::printf("%u",n);
        engine.Test({n});
        std::puts("");
    }
    return 0;
}
} // namespace commandscene
