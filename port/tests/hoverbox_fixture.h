#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace hoverbox {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline std::vector<std::string> Names() {
    std::vector<std::string> names;
    for (int n=1;n<=6;++n) {
        auto suffix="_g"+std::to_string(n);
        for (auto* key:{"hoverunit","health","vet","shield","health_bar","shield_bar","vet_bar",
            "label_name","label_casual","label_devname","label_health","label_shield","label_rank",
            "label_mass","label_energy","label_research","label_count","icon"})
            names.push_back(key+suffix);
        for (int i=1;i<=5;++i) names.push_back("vet_rank_"+std::to_string(i)+suffix);
    }
    for (auto* key:{"health_bar","icon","label_name","count_g4","resource_g2","mass_g2","energy_g2",
                    "research_g2","vet_rank_1","vet_rank_2","vet_rank_3","vet_rank_4","vet_rank_5"})
        names.emplace_back(key);
    return names;
}

struct Input {
    U seed;
    bool Controller() const { return seed&1; }
    bool Visible() const { return seed&2; }
    bool Active() const { return seed&4; }
    bool Script() const { return !(seed&8); }
    bool Include(U i) const { return !(seed&16) || ((i*13+seed/32)%7>1); }
    bool Allowed() const { return !(seed&32); }
    bool Hidden(U i) const { return (seed>>(6+i))&1; }
    bool Request(U i) const { return (seed>>(10+i))&1; }
    std::vector<std::string> Files() const {
        static const char* names[]{"","a.dds","a_h.dds","b_d.dds","a_d.dds.x","a_H.dds","a.dds",
            "/textures/ui/common/icons/hud/units/this_is_a_long_icon_name.dds","_h.dds/a.dds","z.dds"};
        std::vector<std::string> out;
        for (U i=0;i<seed%12;++i) out.emplace_back(names[(seed+i)%10]);
        return out;
    }
};
inline void Alias(const char* name) { Check(!std::strcmp(name,"hover_box")); }
inline void Trace(bool visible,bool active,bool allowed) { std::printf(" %d%d%d",visible,active,allowed); }
inline void Path(const char* name,const char* pattern,bool recursive) {
    Check(!recursive && !std::strcmp(pattern,"*.dds"));
    std::printf(" %s",name);
}
inline void Script(const char* name) { Check(!std::strcmp(name,"/lua/sim/Experience.lua")); }
template<class Player>
int Run(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):32;
    Player player;
    for (int i=0;i<count;++i) {
        U seed=i<16?U(i):U(i)*2654435761u;
        std::printf("%d",i);
        player.Test({seed});
        std::putchar('\n');
    }
    return 0;
}
} // namespace hoverbox
