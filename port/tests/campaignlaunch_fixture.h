#pragma once
#include "campaigndisplay_fixture.h"

namespace campaignlaunch {
using campaignmenu::Check;
using campaignmenu::U;

struct Case {
    U i;
    std::string Operation() const {
        if (i%9==3) return "scenario_name_over_sso_boundary_"+std::to_string(i);
        return "SC2_CA_"+std::to_string(i%121);
    }
    const char* Faction() const {
        constexpr const char* names[]{"UEF","Tutorial","Cybran","Illuminate","Other","uef"};
        return names[i%6];
    }
    int Difficulty() const { return int(i%7)-1; }
    bool NoNis() const { return (i/5)&1; }
    bool Manager() const { return i%4!=0; }
    bool Valid() const { return Manager() && i%5!=1; }
    bool Open() const { return i%7!=2; }
    bool Start() const { return i%11!=4; }
    bool Sink() const { return i%5!=0; }
    bool Update() const { return Sink() && i%3; }
    bool Flush() const { return Sink() && !(Update() && i%7==5); }
    int Current() const { return int((i/3)%3); }
    bool Profile() const { return i%13!=2; }
    U Owner() const { return 0x72023000u+i; }
    U Seed() const { return i*1970327u+0xf72ac085u; }
    U Fallback() const { return 32+i%197; }
    std::string Init() const {
        return std::string("keys='' p=setmetatable({tag='ok'},{__newindex=function(t,k,v) ")+
            "keys=keys..k..'.' rawset(t,k,v) end}) profile={profiles={["+
            std::to_string(Profile()?Current():9)+"]=p}}";
    }
    std::string Verify() const {
        if (!Profile()) return "assert(keys=='' and not p.LastCampaign)";
        return std::string("assert(p.tag=='ok' and p.LastCampaign=='")+Faction()+
            "' and p.LastScenario=='"+Operation()+"' and p.LastDifficulty=="+std::to_string(Difficulty())+
            " and p.NoNis=="+(NoNis()?"true":"false")+
            " and keys=='')";
    }
};

inline void Activate(bool active) { std::printf(" active%d",active); }
inline void Focus(bool front) { std::printf(" focus%d",front); }
inline void Store(const char* key) { std::printf(" store(%s)",key); }
inline void Update() { std::printf(" update"); }
inline void Flush() { std::printf(" flush"); }
inline void Open(const char* name,const char* scenario) { std::printf(" open(%s,%s)",name,scenario); }
inline void Clock() { std::printf(" clock"); }
inline void Game(U owner,const char* label,const char* name,const char* scenario,U seed,
                 bool a,bool b,U c,U d,bool e,int f,bool g,U h,int difficulty,bool noNis,U extra) {
    std::printf(" game%u(%s,%s,%s,%08x,%d%d,%u,%u,%d,%d,%d,%u,%d,%d,%u)",
                owner,label,name,scenario,seed,a,b,c,d,e,f,g,h,difficulty,noNis,extra);
}
inline void Player(U owner,U id,U faction,U extra) {
    std::printf(" player%u(%u,%u,%u)",owner,id,faction,extra);
}
inline void Start(bool force) { std::printf(" start%d",force); }

template<class Probe> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):512;
    Probe p;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        bool result=p.Test(Case{i});
        std::printf(" =%u\n",unsigned(result));
    }
    return 0;
}
} // namespace campaignlaunch