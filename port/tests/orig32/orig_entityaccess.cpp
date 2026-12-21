#include "unit_runtime.h"
#include "engine_stats.h"
#include <cstdarg>
#include "../entityaccess_fixture.h"

namespace entityaccess {
using namespace bvser32;
struct Original {
    unit32::Entity object;
    unit32::Unit unit;
    U sim[0xc00/4]{},blueprint[0x450/4]{};
    static void Time(__time64_t value) {
        auto tm=reinterpret_cast<std::tm*>(Call(0x676e70,{P(&value)}));
        Calendar(tm);
        Require(Call(0x5909f0,{P(&value)})==P(tm));
    }
    void Case(U i,int type) {
        U entity=type==1 ? unit.Entity() : object.Obj();
        const U tables[]={0x1371a24,0x1375a6c,0x137bf74,0x13713b4};
        Word(entity)=tables[type];
        Word(entity+0x194)=Name(i)?P(blueprint):0;
        auto& id=*reinterpret_cast<stats32::Text*>(blueprint+2);
        if (const char* name=Name(i)) {
            id.size=std::strlen(name);id.capacity=15;
            if (id.size<=15) std::strcpy(id.small,name);
            else { id.heap=const_cast<char*>(name);id.capacity=id.size; }
        }
        stats32::Text label{};
        Require(Call(Slot(entity,3),{0,entity},{P(&label)})==P(&label));
        Description(label.c_str(),reinterpret_cast<const void*>(entity),i);
        Call(0x4034a0,{0,P(&label)});
        std::printf(" %u",Call(Slot(entity,12),{0,entity}));
        Word(entity+0x180)=Texture(i);
        Word(entity+0x194)=P(blueprint);
        Word(entity+0x1a4)=P(sim);
        Word(P(sim)+0x920)=i;
        Word(unit.Obj()+0x768)=i&1 ? P(sim) : 0;
        blueprint[0x440/4]=Bits(Scale(i));
        blueprint[0x1b4/4]=Bits(Scale(i+51));
        U asUnit=Call(Slot(entity,4),{0,entity});
        U beam=Call(Slot(entity,9),{0,entity});
        U agent=Call(Slot(entity,11),{0,entity});
        Require(!asUnit || asUnit==unit.Obj());
        Require(!beam || beam==entity);
        Require(!agent || agent==P(sim));
        auto scale=float(CallF(Slot(entity,17),{0,entity}));
        auto progress=float(CallF(Slot(entity,33),{0,entity},{Bits(type==1 || type==2 ? 0.f : Amount(i))}));
        Display(type,asUnit,beam,agent,scale,int(Call(0x67a570,{entity})),progress);
    }
};
static int __cdecl Format(char* out,std::size_t n,const char* fmt,va_list args) {
    return _vsnprintf(out,n,fmt,args);
}
static std::tm* __cdecl Clock(const __time64_t* value) { return _gmtime64(value); }
} // namespace entityaccess

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0xf21edc,reinterpret_cast<void*>(&entityaccess::Format));
    HookJump(0xefe585,reinterpret_cast<void*>(&entityaccess::Clock));
    return entityaccess::Run<entityaccess::Original>(argc>1?std::atoi(argv[1]):512);
}
