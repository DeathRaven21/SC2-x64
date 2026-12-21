#include "blueprint_types.h"
#include "../fxcurves_fixture.h"

namespace fxcurves {
using bvser32::Word;
using bvser32::Lookup;
using bvser32::Slot;
static U type,curve,curves,keys;

struct List {
    U storage[4+2*12]{};
    U p=P(storage);
    List() {
        storage[0]=storage[1]=storage[3]=p+16;
        storage[2]=p+16+2*48;
    }
    ~List() {
        Resize(0);
        if (storage[0]!=storage[3]) Call(0xefe003,{},{storage[0]});
    }
    U Count() const { return Call(Slot(curves,1),{0,curves},{p}); }
    void Resize(U n) {
        Call(Slot(curves,2),{0,curves},{p,n});
        Check(Count()==n);
    }
    U At(U i) const {
        U ref[2]{},copy[2]{};
        Call(Slot(curves,0),{0,curves},{P(ref),p,i});
        Check(ref[1]==curve && ref[0]==storage[0]+i*48);
        Call(0x741210,{ref[0],0,0,0,P(copy)});
        Check(copy[0]==ref[0] && copy[1]==curve);
        return ref[0];
    }
    void Fill(U n) {
        Resize(fxcurves::Count(n));
        for (U j=0;j<Count();++j) {
            U q=At(j),k=n+j;
            for (U i=0;i<4;++i) Word(q+4*i)=floats::Bits(Number(k,i));
            Call(Slot(keys,2),{0,keys},{q+16,Keys(k)});
            for (U i=0;i<3*Keys(k);++i) Word(Word(q+16)+i*4)=floats::Bits(Number(k,i+4));
        }
    }
    void Change(U n) {
        if (n%2) {
            List extra;
            extra.Fill(n+3);
            U old=Count(),at=old?old/2:0;
            Call(0x740fd0,{old+extra.Count()+7,0,0,0,p},
                 {storage[0]+at*48,extra.storage[0],extra.storage[1]});
            Check(Count()==old+extra.Count());
        }
        if (n%3==1 && Count()>2) {
            U old=Count();
            Call(0x740f50,{0,storage[0]+96,0,0,0,p},{storage[0]+48});
            Check(Count()==old-1);
        }
        if (n%4==1) {
            List fill;
            fill.Fill(7);
            Call(0x740c90,{0,Count()+3,p},{fill.At(1)});
        }
        Call(0x740f10,{p},{n%13});
    }
    void Dump() const {
        std::printf("%u ",Count());
        for (U j=0;j<Count();++j) {
            U q=At(j);
            for (U i=0;i<4;++i) std::printf("%08x",Word(q+4*i));
            for (U i=Word(q+16);i!=Word(q+20);i+=4) std::printf("%08x",Word(i));
            std::putchar('.');
        }
    }
};
struct Original {
    static void Init() {
        blueprint32::Register();
        for (U f:{0x1066f80,0x1066fa0,0x1066fe0,0x1067000,
                  0x1068c90,0x1068cb0,0x1068cf0,0x1068d10,0x1068d30,0x1068d50,0x10775d0,0xb661b0}) Call(f);
        type=bptest::Describe(0x154ca8c,16);
        bptest::ReleaseType(type);
        curve=Lookup(0x1536e10);
        curves=Call(Slot(type,6),{0,type});
        keys=Call(Slot(Lookup(0x1536e54),6),{0,Lookup(0x1536e54)});
        Check(curves==type+100 && Slot(curves,0)==0x740850 && Slot(curves,2)==0x7407d0);
    }
    static void Finish() {
        for (U f:{0x10ac0f0,0x109f1c0,0x109f160,0x109f130,0x109f100,0x109f0a0,0x109f040,
                  0x109f010,0x109efb0}) Call(f);
    }
    void Save(FILE* file,U n) {
        List v;
        v.Fill(n);v.Change(n);
        bptest::Lexical(type,v.p);
        bvser32::Writer a(file);
        if (n%3) Call(0x740b70,{},{P(&a),v.p,0,0});
        else a.Write(type,v.storage);
    }
    void Load(FILE* file,U n) {
        List v;
        v.Fill(n+13);
        bvser32::Reader a(file);
        if (n%3) Call(0x740a40,{},{P(&a),v.p,0,0});
        else a.Read(type,v.storage);
        v.Dump();
    }
};
} // namespace fxcurves
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return fxcurves::Cases<fxcurves::Original>(argc,argv,"fxcurves32.tmp");
}
