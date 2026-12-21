#include "unit_motion_archive.h"
#include "unit_runtime.h"
#include "sim_economy.h"
#include "../motionser_fixture.h"
#include <limits>

namespace motionser {
using namespace bvser32;
struct Original {
    unit32::Unit actor,platform;
    U t=0,unit=0;
    Original() {
        Redirect();
        unit32::RegisterUnits();
        for (U f:{0x1067060,0x10670c0,0x1067330,0x1067e10,0x1067e30,0x107fdd0}) Call(f);
        for (U f:{0x7b46b0,0x7b46e0,0x7b4af0,0x7b4710,0x7b47c0,0x7b47f0,0x7b4b50,0x7b4820}) Call(f);
        simecon32::RegisterEconomy();
        motion32::RegisterMotion();
        Call(0xb661b0);
        t=Lookup(0x1551f50);unit=Lookup(0x1541984);
        Check(t && Word(t+8)==0x1e8 && Word(t+0x18)==0x7b4740);
        std::puts(reinterpret_cast<const char*>(Call(Slot(t,3),{0,t})));
        for (U f:{0x7b2080,0x7b20e0}) {
            U v[26]{};
            Call(0xb5cb00,{0,P(v)});
            Call(f,{0,P(v),0,0,P(v)},{0});
            Check(v[0]==0x131f4a4);
        }
        Call(0x7b2120);
    }
    ~Original() { motion32::FinishMotion();simecon32::FinishEconomy(); }
    void Bind(U a,bool reading) {
        for (U u:{actor.Obj(),platform.Obj()}) {
            U ref[]{u,unit};
            if (reading) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,a});
        }
    }
    static unsigned char& B(U p) { return *reinterpret_cast<unsigned char*>(p); }
    static float& F(U p) { return *reinterpret_cast<float*>(p); }
    template<class T> static void Field(T& value,T expected,bool read) {
        if (read) Check(value==expected);
        else value=expected;
    }
    void Values(U p,const Data& d,bool read) {
        if (d.Defaults()) {
            Check(!Word(p) && !Word(p+0x120) && !Word(p+0x164));
            Check(F(p+0x10)==1 && F(p+0x54)==0 && F(p+0x5c)==std::numeric_limits<float>::infinity());
            Check(Word(p+0x7c)==1 && B(p+0x90) && F(p+0x98)==1 && !Word(p+0xb0));
            Check(F(p+0x12c)==1 && F(p+0x148)==1 && F(p+0x1e4)==std::numeric_limits<float>::max());
            return;
        }
        Field(Word(p),d.Unit()?actor.Obj():0u,read);
        U platformId=d.Platform()==1?actor.Obj():d.Platform()==2?platform.Obj():0;
        if (!read) Call(0x664000,{p+0x120,platformId});
        else {
            Check(Word(p+0x120)==(platformId?platformId+4:0));
            if (platformId) Check(Word(platformId+4)==p+0x120);
        }
        auto floats=[&](U start,U end) {
            for (U off=start;off<end;off+=4) Field(F(p+off),d.Real(off),read);
        };
        auto ints=[&](U start,U end) {
            for (U off=start;off<end;off+=4) Field(Word(p+off),U(d.Integer(off)),read);
        };
        floats(4,0x74);ints(0x74,0x8c);
        for (U j=0x8c;j<=0x92;++j) Field(B(p+j),static_cast<unsigned char>(d.Flag(j)),read);
        floats(0x94,0xa0);ints(0xa0,0xb4);floats(0xb4,0x120);
        floats(0x128,0x164);floats(0x168,0x174);floats(0x1d8,0x1e8);
        if (!read && d.Request()) {
            Word(p+0x164)=Call(0xefe00e,{},{32});
            Call(0x8a5210,{Word(p+0x164)});
        }
        U r=Word(p+0x164);
        Check(bool(r)==d.Request());
        if (r) for (U j=0;j<6;++j) Field(F(r+8+4*j),d.Real(0x1e8+4*j),read);
    }
    void Save(FILE* file,U i) {
        Data d{i};
        U raw[0x1e8/4]{},p=P(raw);
        Check(Call(0x7b21a0,{p})==p);
        Values(p,d,false);
        {
            Writer writer(file);
            U a=P(&writer),ref[2]{},owner[2]{};
            Bind(a,false);
            Call(0x7b4f40,{p,0,0,0,P(ref)});
            Check(ref[0]==p && ref[1]==t);
            if (d.Direct()) {
                Call(0xb67050,{P(ref),0,0,0,0,a});
                Call(i&1?0x7b4f80:0x7b4fa0,{p},{a});
            } else Check(Call(0x7acde0,{P(owner),p},{a})==a);
        }
        Call(0x7b2b40,{0,0,0,0,0,p});
        Check(!Word(actor.Obj()+4) && !Word(platform.Obj()+4));
    }
    void Load(FILE* file,U i) {
        Data d{i};
        Reader reader(file);
        U a=P(&reader),owner[2]{},p=0;
        Bind(a,true);
        if (d.Direct()) {
            U result[6]{};
            Call(0x7b4f30,{0,0,0,0,P(result)});
            p=result[0];
            Check(p && result[1]==t && result[4]==1);
            Call(0xb668c0,{0,0,0,0,0,a},{P(result)});
            Call(i&1?0x7b4f70:0x7b4f90,{p},{a});
        } else Call(0x7acd70,{P(owner),0,0,0,0,a},{P(&p)});
        Check(p!=0);
        Values(p,d,true);
        Call(0x7b4f10,{},{p});
        Check(!Word(actor.Obj()+4) && !Word(platform.Obj()+4));
    }
};
} // namespace motionser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return entityser::Run<motionser::Original>(argc>1?std::atoi(argv[1]):1024);
}
