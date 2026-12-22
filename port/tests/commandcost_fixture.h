#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace commandcost {
using U=std::uint32_t;
struct Frame {
    unsigned gate,flags;
    const char *mass,*energy;
    float availableMass,availableEnergy;
    int counts[4];
};
constexpr const char* names[]={"grp_cmd_res_ttip","label_mass_g2","label_energy_g2",
                               "label_nuke_g2","label_anti_nuke_g2","label_emp_g2","label_redirect_nuke_g2"};
static U lookups;
static U Shortage(const char* key) {
    if (std::strcmp(key,"build_need_resources")) std::abort();
    return 0xff498c20u+(++lookups);
}
template<class Player> int Run(int n) {
    Player p;
    U seed=0x583e7u;
    auto rand=[&](unsigned bound) { seed=1664525*seed+1013904223; return (seed>>8)%bound; };
    const char* costs[]={"12","0","-10","17.5"," \t+24","36 mass","label","000000000000000000008","",
                         "16777217","  120 units needed","2147483647","-9.6"};
    auto cost=[&] { return costs[rand(sizeof(costs)/sizeof(*costs))]; };
    auto balance=[&](const char* text) {
        auto amount=float(std::atoi(text));
        switch (rand(6)) {
        case 0:return amount;
        case 1:return amount+.1f;
        case 2:return amount-.1f;
        default:return float(int(rand(200))-40)*.5f;
        }
    };
    for (int i=0;i<n;++i) {
        Frame f{};
        f.gate=i<16?0:rand(13);
        f.flags=unsigned(i)&15;
        f.mass=cost();f.energy=cost();
        f.availableMass=balance(f.mass);f.availableEnergy=balance(f.energy);
        for (int& k:f.counts) k=int(rand(400))-100;
        if (i%37==1) { f.counts[0]=2147483647; f.counts[1]=-2147483647; }
        lookups=0;
        p.Update(f);
        std::printf("%08x %08x %u",p.Color(1),p.Color(2),lookups);
        for (int k=3;k<7;++k) std::printf(" %d:%s",int(p.Visible(k)),p.Text(k).c_str());
        std::puts("");
    }
    return 0;
}
} // namespace commandcost
