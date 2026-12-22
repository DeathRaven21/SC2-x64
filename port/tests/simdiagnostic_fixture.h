#pragma once
#include "float_fixture.h"
#include <string>

namespace simdiagnostic {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"simdiagnostic line %d\n",line);std::abort(); }
}
struct Point { float x,y,z; };
constexpr const char* names[]{"sim_TestFunc","SimLog","SimWarn","SimError","SimAssert","SimCrash"};
inline void Message(const char* text,U sim) {
    if (!std::strncmp(text,"sim=0x",6)) {
        char expected[32]{};
        std::snprintf(expected,sizeof expected,"sim=0x%08x",sim);
        Check(!std::strcmp(text,expected));
        text="sim=SELF";
    }
    std::printf("[%s]",text);
}
template<class Driver> int Cases(int n) {
    Driver d;
    for (U i=0;i<6;++i) d.CheckCommand(i);
    constexpr const char* scripts[]{
        "sim_TestFunc", "sIM_teStfunc \"alpha beta\" \"x;y\"",
        "sim_TestVarBool on;sim_TestVar -522;sim_TestVarUByte 255;sim_TestFunc xy",
        "sim_TestVarStr \"a string longer than sixteen\"; sim_TestVarFloat -17.125; sim_TestFunc",
        "SimLog", "SimLog \"first and second\" 333 \"%s %d\"",
        "SimWarn one;SimError two;SimAssert three", "SimCrash debug",
        "sim_TestVarBool off;sim_TestVar += 13;sim_TestVarUByte += 7;sim_TestFunc \"\"",
        "sim_TestVarFloat 0.75; sim_TestVarStr tiny;sim_TestFunc a b c d e",
        "SimLog \"a%08x\"; sim_TestFunc \"arg=32\"",
        "sim_TestFunc \"123456789012345678901\";SimLog Done; SimWarn 3"
    };
    for (int i=0;i<n;++i) {
        U index=U(i)%12;
        Point p{float(i-35)*.125f,-0.f,float(i+3)*-.125f};
        switch ((i/12)%7) {
        case 1:p.x=floats::FromBits(0x7fc00001);break;
        case 2:p.y=floats::FromBits(0xffc02222);break;
        case 3:p.z=floats::FromBits(0x7fc01234);break;
        case 4:p.x=17.75f;p.y=-21.25f;break;
        }
        const char* army=i&1 ? "ARMY_1":"A very long army name";
        const char* player=i&2 ? "Long player name with spaces":"Player";
        bool cheats=index!=7 && i%13!=12;
        d.Run(scripts[index],cheats,p,i%3 ? player:nullptr,army,U(i)%11,U(i)%17);
        d.Trace();
        std::puts("");
    }
    return 0;
}
} // namespace simdiagnostic
