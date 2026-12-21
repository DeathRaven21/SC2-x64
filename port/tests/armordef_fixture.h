#pragma once
#include <string>
#include <cstdlib>
#include <cstdio>
#include <cstring>
namespace armor {
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Emit(const char* p) { std::printf("[%s]",p); }
template<class Driver> int Cases(unsigned count) {
    Driver d;
    const char* armorNames[]={"light","HEAVY","Light","Empty","unknown","","SIEGE"};
    const char* modules[]={"nil","{}","{armordefinition=3}","{armordefinition={}}",
        "{ArmorDefinition={{'light','wrong'}}}",
        "setmetatable({},{__index={armordefinition={{'light','inherited'}}}})",
        "{armordefinition={{'Light','first','first','large damage modifier text'},"
        "{'HEAVY','high','low'}, {'LIGHT','second'}, {'Empty'}, {'','blank'},"
        "{'Siege','normal 0.75','missile 1.1','\\000hidden'}}}"};
    for (unsigned i=0;i<count;++i) {
        const unsigned k=i%13;
        std::string source="function import(name) path=name return ";
        source+=modules[k<6?k:6];
        source+=" end";
        d.Run(source,armorNames[(i/13+i)%7]);
        std::puts("");
    }
    return 0;
}
} // namespace armor
