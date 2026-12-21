#pragma once
#include "float_fixture.h"
#include <string>

namespace damage {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"damage line %d\n",line);std::abort(); }
}
constexpr char assign[]=
    "assert(not hit:GetInstigator() and not hit:GetTarget());"
    "hit:SetTarget(entity); hit:SetInstigator(entity); "
    "assert(hit:GetTarget()==entity and hit:GetInstigator()==entity)";
constexpr char empty[]="assert(not hit:GetTarget() and not hit:GetInstigator())";
constexpr char expired[]="assert(not pcall(hit.GetInstigator,hit))";
struct Sample {
    std::string type;
    U range[2],origin[3],amount,vector[3];
    explicit Sample(U i) : type(i%53,char('A'+i%26)) {
        floats::Random r{i+0x860000u};
        for (auto& u:range) u=r.Next();
        for (auto& u:origin) u=r.Next();
        amount=i%17 ? r.Next():0x7fa00001u;
        for (auto& u:vector) u=r.Next();
    }
};
template<class Driver> int Run(int argc,char** argv) {
    Driver d;
    U count=argc>1?std::strtoul(argv[1],nullptr,10):512;
    for (U i=0;i<count;++i) d.Step(i,Sample(i));
    return 0;
}
} // namespace damage
