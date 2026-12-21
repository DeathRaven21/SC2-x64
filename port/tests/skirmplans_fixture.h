#pragma once
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace skirmplans {
using U=unsigned;
inline bool Launch(int argc,char** argv) {
    return argc>1 && std::strcmp(argv[1],"--launch")==0;
}
struct Squad {
    int min=0,max=0;
    std::string category,role,formation;
};
struct Record {
    std::string id,pattern,primary,alternate;
    std::vector<Squad> squads;
    U count=0;
    bool scarce=false,change=false,launch=false;
    int Members(const Squad& s) const {
        return scarce && s.min ? s.min-1:std::max(1,s.min);
    }
    int Index(const char* category) const {
        for (U j=0;j<squads.size();++j) if (category==squads[j].category) return int(j);
        return -1;
    }
};
inline std::string Line() {
    char text[256];
    if (!std::fgets(text,sizeof text,stdin)) std::abort();
    auto n=std::strcspn(text,"\r\n");
    if (!text[n] || !n) std::abort();
    return std::string(text,n);
}
inline int Number(int high) {
    auto s=Line();
    char* last=nullptr;
    long x=std::strtol(s.c_str(),&last,10);
    if (*last || x<0 || x>high) std::abort();
    return int(x);
}
inline Record Read() {
    Record r;
    r.id=Line();r.pattern=Line();r.primary=Line();r.alternate=Line();
    int n=Number(2);
    for (int i=0;i<n;++i)
        r.squads.push_back({Number(24),Number(10000),Line(),Line(),Line()});
    return r;
}
inline Record Example(int i) {
    constexpr const char* plans[]{"NeuralLandAttack","NeuralBomberAttack","AirGuardBase",
        "Nuke","Artillery","MassFab","Aegis","LandGuardExpansion"};
    Record r{"Form Sample","SampleLongTemplate",plans[(i/3)%8],
             i/3%2?"-":"LandAttack",{{1+i/6%21,30,"ARMED MOBILE","Attack","None"}}};
    if (i/3%2) r.squads.push_back({0,3,"ANTIAIR SUPPORT","Attack","AttackFormation"});
    return r;
}

template<class Driver> int Cases(int argc,char** argv) {
    bool supplied=Launch(argc,argv) || (argc>1 && std::strcmp(argv[1],"--input")==0);
    int n=supplied ? Number(5000)*3:argc>1 ? std::atoi(argv[1]):192;
    if (n<=0) return 2;
    Record r;
    for (int i=0;i<n;++i) {
        if (!(i%3)) r=supplied ? Read():Example(i);
        r.change=i%3==1;r.scarce=i%3==2;r.launch=Launch(argc,argv);
        r.count=0;
        bool required=false;
        for (auto& s:r.squads) {
            if (s.min>s.max || s.max<1 || s.role!="Attack") return 2;
            r.count+=r.Members(s);
            required|=s.min!=0;
        }
        if (!required || r.count>24) return 2;
        std::printf("%d ",i);
        Driver d(r);
        d.FormPlan();
        d.Finish();
        std::putchar('\n');
    }
    return 0;
}
} // namespace skirmplans
