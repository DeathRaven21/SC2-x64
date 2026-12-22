#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace hoverunit {
using U=unsigned;
// Four units followed by an ordinary entity, an empty slot and a missing ID.
inline constexpr U attached[]{2,7,0x10000009u,0x80000011u,0x83000034u,0x83000038u,6};
inline U Raw(float value) { U bits; std::memcpy(&bits,&value,4); return bits; }
inline constexpr const char* script=R"lua(
function LOC(name) return '('..name..')' end
module={Experience={
   xp={ExperienceToLevel={75,25,100,150,50}},
   xmax={ExperienceToLevel={40,80,120,160,200,240}},
   none={ExperienceToLevel={}},
}}
)lua";
constexpr const char* categories[]={"","TRANSPORTATION","NAVALCARRIER","CARRIER","UNITLAUNCHER"};
constexpr const char* xpNames[]={"","xp","xmax","none"};

struct Input {
    bool thumbnail,owned,hide,point;
    unsigned category,flags,level;
    float maximum,health,shield,capacity,energy,mass,research;
    const char *custom,*xp,*title,*desc;
    int slots;
    Input(unsigned i) {
        thumbnail=i%13==4;
        owned=i%9!=2;
        hide=i%31==19;
        point=i%53!=25;
        category=i&4?(i/7)%5:0;
        flags=i%17==9?3u:4u<<(i%3);
        level=i*13%260;
        maximum=i%37==16?0.f:101.f;
        health=float(int(i*31%143)-10);
        shield=float(int(i*37%139)-11);
        capacity=i&1?100.f:0.f;
        if (i%67==16) capacity=1.e-8f;
        if (i%67==26) capacity=1.e-6f;
        mass=i&4?float(i%11)*1.13f:0.f;
        energy=i&4?float(i%17)*0.33f:0.f;
        research=i&4?float(i%7)*0.02f:0.f;
        if (i%11==4) energy=mass=research=0;
        custom=i%7==3?"Player name":"";
        title=i%11==7?"":"Destroyer";
        desc=i%15==7?"":"Ship";
        xp=xpNames[i&2?1+(i/8)%3:0];
        slots=int(i%32);
    }
};
struct Output {
    unsigned group=0,rankMask=0;
    bool health=false;
    float hp=0,shield=0,vet=0;
    std::string title,description,icon,life,protection,rank,mass,energy,research,count;
    void Print() const {
        std::printf("%u %02x %u %x %x %x",group,rankMask,health,Raw(hp),Raw(shield),Raw(vet));
        for (auto* s:{&title,&description,&icon,&life,&protection,&rank,&mass,&energy,&research,&count})
            std::printf("|%s",s->c_str());
        std::putchar('\n');
    }
};
template<class Player>
int Run(int argc,char** argv) {
    Player p;
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) p.Show(Input(unsigned(i))).Print();
    return 0;
}
} // namespace hoverunit
