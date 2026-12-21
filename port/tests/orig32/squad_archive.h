#pragma once
#include "army_archive.h"
#include "../squadser_fixture.h"

namespace squad32 {
using namespace bvser32;
using squadser::Sample;
using squadser::Require;

inline void CheckHelper(U slot,U load,U save,U ctor,U other,U unlink,U second) {
    for (U f:{ctor,other}) {
        auto p=Call(f);
        Require(p==slot && Word(p+12)==load && Word(p+16)==save);
        Call(f==ctor ? unlink:second);
        Require(Word(p+4)==p+4 && Word(p+8)==p+4);
    }
}
inline void Register() {
    armyserde32::Register();
    CheckHelper(0x18e3e3c,0x840bc0,0x84a060,0x840b30,0x849540,0x840b60,0x840b90);
    CheckHelper(0x18e3e50,0x840c50,0x840c60,0x840c70,0x8495a0,0x840ca0,0x840cd0);
    for (U f:{0x107eb90,0x107ebb0,0x107c9a0,0x107ec10,0x107ec50,0xb661b0}) Call(f);
}
inline void Finish() {
    for (U f:{0x10b1030,0x10b1000,0x10b0f70,0x10b0f60,0x10af070,0x10aefe0}) Call(f);
    armyserde32::Finish();
}

inline void Text(U p,const std::string& s) {
    Call(0x405770,{0,p},{P(s.data()),U(s.size())});
}
inline const char* Text(U p) { return reinterpret_cast<stats32::Text*>(p)->c_str(); }

struct Platoon {
    alignas(8) U words[0x150/4]{};
    U p=P(words);
    Platoon() { Require(Call(0x840e40,{},{p})==p); }
    Platoon(const Platoon&)=delete;
    ~Platoon() { Call(0x840fb0,{0,p},{0}); }
};
struct References {
    U sim=0x1381b24;
    unit32::Unit units[4];
    void Bind(U a,bool read) {
        for (U i=0;i<5;++i) {
            U ref[]{i ? units[i-1].Obj():P(&sim),Lookup(i ? 0x1541984:0x153feb4)};
            if (read) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,a});
        }
    }
    void Fill(U s,const Sample& d,U k) {
        Word(s+0x58)=P(&sim);
        Word(s+0x28)=d.Class(k);
        Text(s+0x2c,d.Formation(k));
        for (U j=0;j<d.Size(k);++j) {
            Word(Word(s+12))=units[j].Entity();
            Word(s+12)+=4;
        }
        U t=Lookup(0x1557050),idx=Call(Slot(t,6),{0,t});
        Call(Slot(idx,2),{0,idx},{s+0x48,d.Priorities(k)});
        for (U j=0;j<d.Priorities(k);++j) {
            U ref[2]{},out[3]{};
            Call(Slot(idx,0),{0,idx},{P(ref),s+0x48,j});
            Call(0x404650,{0,0,0,0,d.Bit(k,j),P(out)},{ref[0]+8});
        }
    }
    void Check(U s,const Sample& d,U k) {
        Require(Word(s+0x58)==P(&sim) && Word(s+0x28)==d.Class(k));
        Require(Text(s+0x2c)==d.Formation(k));
        Require((Word(s+12)-Word(s+8))/4==d.Size(k));
        for (U j=0;j<d.Size(k);++j) Require(Word(Word(s+8)+4*j)==units[j].Entity());
        U priorities=Word(s+0x4c);
        Require((Word(s+0x50)-priorities)/40==d.Priorities(k));
        for (U j=0;j<d.Priorities(k);++j)
            Require(Call(0x4045a0,{0,d.Bit(k,j),priorities+40*j+8})&1);
    }
    void Populate(U p,const Sample& d) {
        for (U k=0;k<d.Count();++k) {
            U s=Call(0xefe00e,{},{0x60});
            Call(0x83fe70,{},{s});
            Fill(s,d,k);
            Call(0x849890,{p+0x38},{Word(p+0x3c),P(&s),P(&s)+4});
        }
    }
    void Verify(U p,const Sample& d) {
        U base=Word(p+0x38);
        Require((Word(p+0x3c)-base)/4==d.Count());
        for (U k=0;k<d.Count();++k) Check(Word(base+k*4),d,k);
    }
};
} // namespace squad32
