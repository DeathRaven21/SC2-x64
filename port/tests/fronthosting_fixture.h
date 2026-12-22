#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace fronthosting {
using U=unsigned;
using ID=std::uint64_t;
inline U trial;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"frontend hosting %u %d\n",trial,line);std::abort(); }
}
inline bool Platform() { return trial&8; }
inline bool Profile() { return trial%13>2; }
inline bool Ready() { return trial%5!=2; }
inline bool Existing() { return trial%7==2; }
inline bool Controller() { return trial&16; }
inline bool Reject() { return trial&32; }
inline bool Multiplayer() { return trial&64; }
inline bool HasScenario() { return trial%11!=2; }
inline bool Identity() { return Platform() || trial%3!=2; }
inline U Operation() { return trial%8; }
inline U Mode() { return Operation()==5?2:Operation()==6?0:1; }
inline U InitialMode() { return (trial/3)%4; }
inline U Input() { return trial*0x18ca57u+0x89182746u; }
inline U Ticks() { return 0xffffffffu-trial*3217u; }
inline U Start() { return 0xb1234567u+trial*0x10203040u; }
inline U Elapsed() { return Ticks()-Start(); }
inline ID User() { return (ID(Input())<<32)|(trial+1399u); }
inline const char* Display(ID user) {
    Check(user==User());
    return trial%3?"Player8":"Long player display name";
}
inline U Bits(float f) { U n;std::memcpy(&n,&f,4);return n; }
inline float Value(U i) {
    const float choices[]{0,80.25f,199.75f,200,471.5f,-313.25f};
    return choices[(trial/5+i*3)%6];
}
inline std::string Name() { return trial%3?"local":"A synthetic long lobby name"; }
inline std::string Description() { return trial%4?"description":"A synthetic long description"; }
inline std::string Detail() { return trial&128?"packed":"Detail with a longer value"; }
inline bool Flag(U n) { return (Input()>>(n+4))&1; }
inline const char* MapID() { return trial%3?"map1":"customised_synthetic_map"; }
inline const char* Scenario() { return trial%3?"/fixture/one_scenario.lua":"test.lua"; }
inline void Created() { std::printf(" create"); }
inline void Trim() { std::printf(" trim"); }
inline void Focus() { std::printf(" focus"); }
inline void Data(const char* id,const char* scenario,const char* name,const char* description,
                 const char* detail,U size,U port,U ticks,bool multiplayer,int requested,
                 bool a,bool b,bool c,bool d,U value) {
    std::printf(" game[%s %s %s %s %s] %u.%u.%x.%d.%d.%d%d%d%d.%x",id,scenario,name,description,detail,
                size,port,ticks,multiplayer,requested,a,b,c,d,value);
}
inline void Player(const char* name,ID id,U index,bool local,bool disconnected,float rating) {
    std::printf(" player[%s] %llx.%x.%d%d.%x",name,(unsigned long long)id,index,local,disconnected,Bits(rating));
}
inline void Inspect(bool result,bool stored,bool attached,bool active,U mode,float first,float second) {
    std::printf(" [%d%d%d%d %x %x %x]",result,stored,attached,active,mode,Bits(first),Bits(second));
}
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (trial=0;trial<n;++trial) {
        std::printf("%u",trial);
        Probe probe;
        probe.Run();
        probe.Run();
        std::putchar('\n');
    }
    return 0;
}
} // namespace fronthosting
