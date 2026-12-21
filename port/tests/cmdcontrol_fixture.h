#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace cmdcontrol {
using U=std::uint32_t;
inline void Check(bool value) { if (!value) std::abort(); }
inline void Show(U value) { std::printf(" %u",value); }
inline void Name(const char* value) { std::printf(" [%s]",value); }

constexpr char callbacks[]=
    "log='';actor={OnPaused=function() log=log..'P' end,OnUnpaused=function() log=log..'U' end};";
struct Data {
    U n,kind,selector,mode;
    bool pause,again,enabled,escape,blocked,noRush,bypass,building;
    U caps,toggles;
    std::uint64_t states;
    float progress;
    explicit Data(U i):n(i/3),kind(i%3),selector(n%16),mode((n/16)%24),
        pause(n&1),again(n&2),enabled(mode!=1),escape(mode==2 || mode==3),
        blocked(mode==2 || mode==4),noRush(mode==5 || mode==6),bypass(mode==5),
        building(mode==8),caps(n&4?0x100000:0),toggles(n&8?64:0),
        states((mode==10 || mode==11 || mode==12 || mode==16?32ull:0) |
               (mode==13 || mode==16?1ull<<52:0)),
        progress(mode==11?0.5f:mode==12?0.25f:0.75f) {}
    const char* Id(U i) const { return i==0?"alpha":i==1?"Beta":"alpha"; }
    const char* Slot(U i) const { return i==0?"":i==1?"Gate":"Second"; }
    U CommandType() const { return mode==17 || mode==18 || mode==19?1:0; }
    std::string Script() const {
        if (!kind) return callbacks;
        if (kind==1) {
            static const char* layers[]={"nil","'Default'","'Dynamic'","'UCL_Default'","'default'","'bogus'"};
            static const char* flags[]={"nil","true","false","0","''"};
            static const char* sets[]={"nil","{}","{'skin',3,true,'blue','red'}",
                "{x='long texture costume',z='x',y='head'}","{'a\\000b','a','a'}"};
            return std::string("data={Layer=")+layers[n%6]+",ClearLayer="+flags[(n/6)%5]+
                ",Apply="+flags[(n/30)%5]+",CostumeSets="+sets[n%5]+"}";
        }
        static const char* selectors[]={"AbilityId=0","AbilityId=1","AbilityId=2","AbilityId=3",
            "AbilityId=-1","AbilityId=1.75","AbilityId='Beta'","AbilityId='alpha'",
            "AbilityId='beta',AbilitySlot='Gate'","AbilityId='1'","AbilitySlot='Second'",
            "AbilitySlot='Gate'","AbilitySlot=''","AbilityId=true,AbilitySlot='Gate'",
            "AbilityId=0,AbilitySlot='Second'",""};
        if (mode==23) return "data=nil";
        return std::string("data={")+selectors[selector]+"}";
    }
};
template<class Driver> int Cases(int argc,char** argv) {
    Driver::Init();
    int n=argc>1?std::atoi(argv[1]):1152;
    for (int i=0;i<n;++i) {
        Data d(i);
        std::printf("%d",i);
        Driver trial(d);
        trial.Run();
        std::puts("");
    }
    return 0;
}
} // namespace cmdcontrol
