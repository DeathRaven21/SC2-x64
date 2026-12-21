#pragma once
#include "game_rules.h"
#include "../animbp_fixture.h"

namespace anim32 {
using namespace blueprint32;
using animtest::Check;

inline void RegisterBase() {
    blueprint32::Register();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    rules32::RegisterRules();
    Call(0x51c3f0);
}
inline void Register() {
    RegisterBase();
    for (U a:{0x1068410u,0x1068430u,0x1068450u,0x1068470u,0x1068490u,0x10684b0u,0x10684d0u,0x1068500u,
              0x1068540u,0x1068560u,0x1068590u,0x10685d0u,0x10685f0u,0x1068610u,0x1068640u,0x1068680u,0x10686a0u})
        Call(a);
    Call(0xb661b0);
}
inline const char* Name(U type) { return reinterpret_cast<const char*>(Call(Slot(type,3),{0,type})); }
inline void Metadata(U t,U size,U drop=0) {
    Check(t && Word(t+8)==size);
    std::printf("%s %u %u %u\n",Name(t),Word(t+12),!!Word(t+16),!!Word(t+24));
    for (U p=Word(t+0x3c);p!=Word(t+0x40);p+=20) {
        U rank=0;
        for (U q=Word(t+0x3c);q!=Word(t+0x40);q+=20) rank+=Word(q+8)<Word(p+8);
        Check(Word(p+8)+Word(Word(p+4)+8)<=size);
        std::printf("%s %s %u %u %s\n",reinterpret_cast<char*>(Word(p)),Name(Word(p+4)),rank,
                    Word(p+12),Word(p+16) ? reinterpret_cast<char*>(Word(p+16)) : "");
    }
    for (int pass=0;pass<(drop ? 2 : 1);++pass) {
        U copy[25]{};
        Call(0xb5cb00,{0,P(copy)});
        copy[0]=Word(t);
        Call(Slot(t,9),{0,P(copy)});
        if (pass) Call(drop,{0,0,0,0,P(copy)});
        else Call(Slot(t,2),{0,P(copy)},{0});
        Check(copy[0]==0x131f4a4 && !copy[15]);
    }
}
inline void Fields(U t,U fn,U count) {
    U copy[25]{};
    Call(0xb5cb00,{0,P(copy)});
    copy[0]=Word(t);
    Call(fn,{P(copy),0,0,0,P(copy)});
    Check(copy[16]-copy[15]==count*20);
    for (U p=copy[15];p!=copy[16];p+=20) {
        bool found=false;
        for (U q=Word(t+0x3c);q!=Word(t+0x40);q+=20)
            found|=!std::memcmp(reinterpret_cast<void*>(p),reinterpret_cast<void*>(q),20);
        Check(found);
    }
    Call(Slot(t,2),{0,P(copy)},{0});
    Check(copy[0]==0x131f4a4 && !copy[15]);
}
inline void Enum(U t,U drop) {
    Check(t && Word(t+8)==4 && !Word(t+0x14) && !Word(t+0x1c));
    std::printf("%s %s",Name(t),reinterpret_cast<const char*>(Word(t+0x64)));
    for (U p=Word(t+0x6c);p!=Word(t+0x70);p+=8)
        std::printf(" %d=%s",int(Word(p)),reinterpret_cast<char*>(Word(p+4)));
    std::puts("");
    for (int pass=0;pass<2;++pass) {
        U copy[30]{};
        Call(0x41f430,{},{P(copy)});
        copy[0]=Word(t);
        Call(Slot(t,9),{0,P(copy)});
        if (pass) Call(drop,{0,0,0,0,P(copy)});
        else Call(Slot(t,2),{0,P(copy)},{0});
        Check(copy[0]==0x131f4a4);
    }
}

inline void Init(U self,Spec& spec,const std::string& name,U constructor,U descriptor,U reference) {
    reftest::Text text;
    text.assign(name.c_str(),name.size());
    Check(Call(constructor,{0,P(&text)},{self,P(&spec)})==self);
    U t=Lookup(descriptor),r[2]{};
    Check(Call(Slot(self,0),{0,self})==t);
    Check(Call(Slot(self,1),{0,self},{P(r)})==P(r) && r[0]==self && r[1]==t);
    if (reference) Check(Call(reference,{self,0,0,0,P(r)})==P(r) && r[0]==self && r[1]==t);
}

struct Event {
    int trigger;
    float time;
    int command,direction;
    stats32::Text first,second;
    int i1,i2;
    float v[3];
    U owner;
};
struct Events {
    stats32::Vector<Event> all;
    stats32::Vector<Event*> groups[3];
    U owner;
};
struct Raw {
    Blueprint bp;
    stats32::Text sca;
    Events events;
    float speed,blend;
    void Make(Spec& spec,const std::string& name) { Init(P(this),spec,name,0x550190,0x1535b54,0x553ad0); }
};
struct Entry { stats32::Text name; int weight; Raw* raw; };
struct Pack {
    Blueprint bp;
    stats32::Vector<Entry> entries;
    int total;
    void Make(Spec& spec,const std::string& name) { Init(P(this),spec,name,0x5509c0,0x1535ba0,0x553be0); }
};
static_assert(sizeof(Event)==96 && sizeof(Events)==68 && sizeof(Raw)==200 && sizeof(Entry)==36 && sizeof(Pack)==116);

struct Fixture {
    script32::State vm;
    void Run(const std::string& s) { blueprint32::Run(vm,s); }
    bool Read(std::string& path,std::string& kind) {
        if (!bpdata::Read(stdin,vm.Get(),path,kind)) return false;
        U obj[5]{};
        Call(0x46f450,{0,P(obj)},{P(vm.wrapper),U(-1)});
        Call(0x426690,{},{vm.Get(),1});
        Set(vm.Get(),obj,"input");
        Release(obj);
        return true;
    }
    void Print() {
        Run("result=encode(input)");
        std::printf(" %s\n",Result(vm).c_str());
    }
};
} // namespace anim32
