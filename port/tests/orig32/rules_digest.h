#pragma once
#include "meshbp.h"
#include "../ruledigest_fixture.h"
#include <cstdarg>

namespace ruledigest {
using namespace bptest;
static const char* __thiscall TypeName(void* type,void*) {
    if (P(type)==0x1535524) return "class Moho::RRuleGameRules";
    Check(P(type)==0x1534e9c);
    return "class Moho::RBlueprint";
}
static int __cdecl Trace(std::string* target,const char* format,...) {
    std::va_list args;
    va_start(args,format);
    char text[1024];
    int n=std::vsnprintf(text,sizeof text,format,args);
    va_end(args);
    Check(n>=0 && std::size_t(n)<sizeof text);
    target->append(text,n);
    return n;
}
struct Driver {
    U raw[0x1f8/4]{},p=P(raw);
    U mesh[6][0x88/4]{},objects[6]{};
    U head[2]{P(head),P(head)};
    static void Setup() {
        mesh32::SetupTypes();
        HookJump(0xefdd2e,reinterpret_cast<void*>(TypeName));
        HookJump(0xf01e92,reinterpret_cast<void*>(Trace));
        for (U f:{0x1067ff0,0x1068010,0x1068c00,0x1068c10,0x1068c30,0x1068c50,
                  0x1068c70,0x106a330}) Call(f);
        auto impl=Describe(0x153b13c,0x1f8);
        ReleaseType(impl);
        Check(Call(0x5acd00)==mesh32::mesh && Call(0x5acd00)==mesh32::mesh);
        Check(!Word(Call(0x5d62d0)+0x24));
    }
    Driver() {
        Check(Call(0x5b38d0,{0,0,0,0,p})==p && raw[0]==0x135eaf4);
        raw[0]=0x135e86c;
        Word(p+0x54)=P(head);
        Word(p+0x1e0)=Word(p+0x1e4)=P(objects);
        Word(p+0x1e8)=P(objects+6);
        Check(Word(Call(0x5d62d0)+0x24)==1);
        U ref[2]{};
        Call(0x54e250,{},{P(ref),p});
        Check(ref[0]==p && ref[1]==Lookup(0x153b13c));
    }
    void Add(const Record& data) {
        U i=Call(0x5acc30,{0,p}),obj=P(mesh[i]);
        reftest::Text name;
        name.assign(data.name.data(),data.name.size());
        Check(Call(0x5acd60,{0,P(&name)},{obj,p})==obj);
        Word(obj+0x70)=floats::Bits(data.zoom);
        Word(obj+0x74)=U(data.sort);
        Word(obj+0x78)=floats::Bits(data.scale);
        *reinterpret_cast<unsigned char*>(obj+0x7d)=data.shadow;
        Check(Call(Slot(obj,0),{0,obj})==mesh32::mesh);
        objects[i]=obj;
        Word(p+0x1e4)+=4;
    }
    void Populate(unsigned map,unsigned n) { Word(p+0x64+map*12)=n; }
    void Footprints(int n) {
        U value[12]{};
        value[10]=15;
        for (int i=0;i<n;++i) {
            auto obj=Call(0x566e90,{},{P(head),head[1],P(value)});
            Call(0x566f20,{0,p+0x50});
            Word(head[1])=obj;
            head[1]=obj;
        }
    }
    std::string Checksum(std::string* text) {
        alignas(8) U context[24]{},digest[4]{};
        Call(0xb7f3f0,{P(context)});
        Call(0x5b7070,{0,p},{P(context),P(text)});
        Call(0xb7fcd0,{0,0,0,0,P(context),P(digest)});
        reftest::Text bytes;
        Call(0xb7f320,{},{P(digest),P(&bytes)});
        return {reftest::Data(bytes),bytes.size};
    }
    ~Driver() {
        for (U obj:objects) if (obj) Call(Slot(obj,2),{0,obj},{0});
        Call(0x566d30,{},{p+0x50});
        if (objects[0]) Call(0x5d6290,{0,p},{0});
        else Call(0x5d63c0,{0,p});
        Check(raw[0]==0x135eaf4 && !Word(Call(0x5d62d0)+0x24));
    }
    static void Finish() {
        Check(!Word(Call(0x5488b0)+0x24));
        for (U f:{0x10a19b0,0x109ef50,0x109ef20,0x109eec0,0x109ee60,
                  0x109ee50,0x109ee30,0x109d5b0,0x109d550}) Call(f);
        mesh32::ShutdownTypes();
    }
};
}
