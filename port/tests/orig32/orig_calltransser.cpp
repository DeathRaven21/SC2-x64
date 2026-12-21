#include "command_build.h"
#include "../calltransser_fixture.h"

namespace calltransser {
using bvser32::Word;
using cmdlist32::Bind;
static U types[2];
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }

struct Original {
    unit32::Unit passenger,carrier;
    U raw[0xb70/4]{0x1381b24};
    U u=passenger.Obj(),v=carrier.Obj(),sim=P(raw),result=0;
    Original() { Word(u+0x1ac)=Word(v+0x1ac)=sim; }
    static void Init() {
        U axis[]{~0u,~0u,~0u};
        Check(Call(0x6c9ff0,{P(axis)})==P(axis) && axis[0]==floats::Bits(1) && !axis[1] && !axis[2]);
        cmdbuild32::Register();
        for (U f:{0xb5d550,0xb6fe20,0xb703a0,0xb700d0,0xb70300,
                  0x1067060,0x10670c0,0x1067330,0x10671e0,
                  0x1071290,0x10712b0,0x10712f0,0x1071310,0xb661b0}) Call(f);
        Check(bvser32::Lookup(0x153fe38));
        for (U i:{0,1}) {
            U t=types[i]=bptest::Describe(i?0x1547c54:0x1547c2c,i?0x78:0x7c);
            Check(Word(t+0x48)==(i?0x6cd170u:0x6cd060u));
            Check(Word(t+20)==(i?0x6caf20u:0x6ca530u) && Word(t+28)==(i?0x6caf10u:0x6ca520u));
            Call(Word(t+0x50),{},{0});
        }
    }
    static void Finish() {
        for (U i:{0,1}) {
            U tmp[26]{};
            Call(0xb5cb00,{0,P(tmp)});tmp[0]=Word(types[i]);
            Call(i?0x6cd580:0x6cd500,{},{P(tmp)});
            Check(tmp[12]-tmp[11]==20 && Word(tmp[11]+4)==cmdbuild32::taskType);
            Call(i?0x6cae60:0x6ca470,{0,P(tmp)},{0});
            Check(tmp[0]==0x131f4a4);
            bptest::ReleaseType(types[i]);
        }
        for (U f:{0x10a88f0,0x10a8890,0x10a8860,0x10a8800,
                  0x109c910,0x109c6d0,0x109c640}) Call(f);
        cmdbuild32::Finish();
    }
    template<class Archive> void Roots(Archive& a,bool read) {
        Bind(a,read,u,cmdqueue32::unitType);
        Bind(a,read,sim,cmdbuild32::simType);
        Bind(a,read,v,cmdqueue32::unitType);
        Bind(a,read,P(&result),cmdbuild32::resultType);
    }
    void Run(FILE* file,U n,bool read) {
        const bool land=n&1;
        U storage[0x7c/4],ref[2]{},type=types[land];
        if (n&2) Call(Word(type+0x48),{},{P(ref)});
        else {
            std::memset(storage,n&8?0x55:0xaa,sizeof(storage));
            Call(Word(type+0x54),{},{P(ref),P(storage)});
            Check(ref[0]==P(storage));
        }
        U p=ref[0],time=p+(land?0x38:0x3c),boarded=p+(land?0x74:0x38);
        Check(p && ref[1]==type && !Word(p+0x1c) && !Word(p+0x30) && !Word(p+0x34));
        Check(!Byte(boarded) && !Word(time) && (land?!Byte(p+0x75):!Word(p+0x78)));
        for (U i=0;i<14;++i) Check(Word(time+4+i*4)==floats::Bits(i%7?0:1));
        if (read) {
            bvser32::Reader a(file);
            Roots(a,true);
            if (n%3) Call(Word(type+28),{},{P(&a),p,0,0});
            else a.Read(type,reinterpret_cast<void*>(p));
        } else {
            Word(p+0x1c)=n&4?u:0;Word(p+0x20)=n&8?sim:0;Word(p+0x24)=n%5;
            Word(p+0x28)=n&16?P(&result):0;Word(p+0x2c)=n/3%4;
            if (n&32) Call(0x630860,{p+0x30,0,0,0,v});
            Byte(boarded)=bool(n&64);Word(time)=floats::Bits(Time(n));
            for (U i=0;i<14;++i) Word(time+4+i*4)=floats::Bits(Component(n,i));
            if (land) Byte(p+0x75)=bool(n&128);
            else Word(p+0x78)=Retries(n);
            bvser32::Writer a(file);
            Roots(a,false);
            if (n%3) Call(Word(type+20),{},{P(&a),p,0,0});
            else a.Write(type,reinterpret_cast<void*>(p));
        }
        Check(Word(p+0x1c)==(n&4?u:0) && Word(p+0x20)==(n&8?sim:0));
        Check(Word(p+0x24)==n%5 && Word(p+0x28)==(n&16?P(&result):0));
        Check(Word(p+0x2c)==n/3%4 && Word(p+0x30)==(n&32?v+4:0));
        Check(Byte(boarded)==bool(n&64) && Word(time)==floats::Bits(Time(n)));
        for (U i=0;i<14;++i) Check(Word(time+4+i*4)==floats::Bits(Component(n,i)));
        if (land) Check(Byte(p+0x75)==bool(n&128));
        else Check(Word(p+0x78)==U(Retries(n)));
        // Original pickup destructors unconditionally clear the passenger's flags and write a result.
        Word(p+0x1c)=u;Word(p+0x28)=P(&result);Byte(boarded)=1;result=0;
        if (land) Byte(p+0x75)=0;
        Call(Word(type+(n&2?0x50:0x5c)),{},{p});
        Check(!Word(v+4) && result==1);
    }
    void Save(FILE* file,U n) { Run(file,n,false); }
    void Load(FILE* file,U n) { Run(file,n,true); }
};
} // namespace calltransser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return calltransser::Cases<calltransser::Original>(argc,argv,"calltransser32.tmp");
}
