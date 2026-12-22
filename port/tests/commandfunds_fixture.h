#pragma once
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <string>

namespace commandfunds {
using U=std::uint32_t;
struct Weapon {
    float energy=0,mass=0;
    bool nuke=false,anti=false;
};
struct Frame {
    U focus=0,count=1,numWeapons=0;
    int ability=-1;
    const char *name="",*resource="";
    float energy=0,mass=0,move=0,amount=0;
    Weapon weapons[4]{};
};
template<class T> int Run(int n) {
    constexpr const char* commands[]={"RULEUCC_SiloBuildNuke","RULEUCC_SiloBuildEMP",
        "RULEUCC_SiloBuildAntiNuke","RULEUCC_SiloBuildRedirectNuke",
        "RULEUCC_Teleport","RULEUCC_Jump","RULEUCC_Stop","ruleucc_jump","unknown",""};
    constexpr const char* sources[]={"mass","energy","ENERGY","mAsS","unit","energy_total","",
                                    "another very long resource"};
    U seed=680597;
    auto random=[&](U size) { seed=seed*1664525+1013904223; return (seed>>8)%size; };
    auto amount=[&] { return (int(random(440))-40)*.1f; };
    auto bits=[](float f) { U u;std::memcpy(&u,&f,4);return u; };
    T player;
    for (int i=0;i<n;++i) {
        Frame f{};
        f.count=1+random(4);
        f.focus=random(13);
        f.name=commands[random(10)];
        f.ability=i%2?int(random(4)):-1;
        f.resource=sources[random(8)];
        f.numWeapons=random(5);
        f.energy=amount()*2;
        f.mass=amount()*2;
        f.move=amount();
        f.amount=amount();
        for (auto& w:f.weapons) w={amount(),amount(),random(3)!=0,random(3)!=0};
        if ((i/2)%3==0) {
            const bool jump=std::strstr(f.name,"Jump") || std::strstr(f.name,"Teleport");
            f.mass=f.count*(f.ability>=0?f.amount:f.weapons[0].mass);
            f.energy=f.count*(f.ability>=0?f.amount:jump?f.move:f.weapons[0].energy);
        }
        float mass=-9,energy=-11;
        bool known=false;
        bool result=player.CanPay(f,i%13==0,known,mass,energy);
        std::printf("%d %d %d %08x %08x\n",i,int(result),int(known),bits(mass),bits(energy));
    }
    return 0;
}
} // namespace commandfunds
