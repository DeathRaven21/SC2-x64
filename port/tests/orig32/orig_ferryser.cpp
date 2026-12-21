#include "command_build.h"
#include "../ferryser_fixture.h"

namespace ferryser {
using bvser32::Word;
using bvser32::Lookup;
using cmdlist32::Bind;
static U types[2];
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }

struct Original {
    unit32::Unit owner,units[3];
    U raw[0xb70/4]{0x1381b24};
    U u=owner.Obj(),sim=P(raw),parent=cmdbuild32::NewChild(),result=0;
    Original() { Word(u+0x1ac)=sim; }
    ~Original() { Call(0x6d8240,{},{parent}); }
    static void Init() {
        cmdbuild32::Register();
        for (U f:{0xb5d550,0xb6fe20,0xb703a0,0x1067e10,0x1067e30,0x1067f30,0x1067f50,
                  0x1072570,0x1072590,0x10725d0,0x10725f0,0xb661b0}) Call(f);
        Check(Lookup(0x152e0f8) && Lookup(0x153fe38) && Lookup(0x1534684));
        constexpr U descriptors[]{0x154875c,0x1548780};
        constexpr U load[]{0x6dcfc0,0x6ded00},save[]{0x6dcfd0,0x6ded10};
        for (U k=0;k<2;++k) {
            U type=types[k]=bptest::Describe(descriptors[k],0x60);
            Check(Word(type+28)==load[k] && Word(type+20)==save[k]);
            Call(Word(type+0x50),{},{0});
            bptest::ReleaseType(type);
        }
    }
    static void Finish() {
        for (U f:{0x10a9260,0x10a9200,0x10a91d0,0x10a9170,0x109d490,0x109d430,
                  0x109d2e0,0x109d2d0}) Call(f);
        cmdbuild32::Finish();
    }
    template<class Archive> void Roots(Archive& a,bool reading) {
        Bind(a,reading,u,cmdqueue32::unitType);
        Bind(a,reading,sim,cmdbuild32::simType);
        Bind(a,reading,parent,cmdbuild32::built);
        Bind(a,reading,P(&result),cmdbuild32::resultType);
        for (auto& unit:units) Bind(a,reading,unit.Obj(),cmdqueue32::unitType);
    }
    U Link(U n,U j) {
        U k=Index(n,j);
        return k?units[k-1].Obj():0;
    }
    void Run(FILE* file,U n,bool read) {
        U k=n&1,type=types[k],storage[0x60/4],ref[2]{};
        if (n&2) Call(Word(type+0x48),{},{P(ref)});
        else {
            std::memset(storage,n&8?0x55:0xaa,sizeof(storage));
            Call(Word(type+0x54),{},{P(ref),P(storage)});
            Check(ref[0]==P(storage));
        }
        U p=ref[0];
        Check(p && ref[1]==type && !Word(p+0x1c) && !Word(p+0x28));
        for (U off=0x30;off<0x60;off+=4) {
            if (!k && off==0x38) Check(!Byte(p+off));
            else Check(!Word(p+off));
        }
        if (read) {
            bvser32::Reader a(file);
            Roots(a,true);
            switch (n/2%3) {
            case 0: a.Read(type,reinterpret_cast<void*>(p));break;
            case 1: Call(Word(type+28),{},{P(&a),p,0,0});break;
            default: Call(k?0x6dfe70:0x6dfbc0,{P(&a)},{p});break;
            }
        } else {
            Word(p+0x1c)=n&4?u:0;Word(p+0x20)=n&8?sim:0;Word(p+0x24)=n%5;
            Word(p+0x28)=n&16?P(&result):0;Word(p+0x2c)=n/3%4;Word(p+0x30)=n&32?parent:0;
            if (!k) {
                Word(p+0x34)=U(Waypoint(n));Byte(p+0x38)=bool(n&64);
                for (U j=0;j<3;++j) Word(p+0x3c+j*4)=floats::Bits(Coordinate(n,j));
            } else for (U j=0;j<9;++j) Word(p+0x3c+j*4)=Cell(n,j);
            for (U j=k?2:0;j<3;++j)
                Call(0x630860,{p+(k?0x34:0x48+j*8),0,0,0,Link(n,j)});
            bvser32::Writer a(file);
            Roots(a,false);
            switch (n/2%3) {
            case 0: a.Write(type,reinterpret_cast<void*>(p));break;
            case 1: Call(Word(type+20),{},{P(&a),p,0,0});break;
            default: Call(k?0x6dff40:0x6dfd00,{P(&a)},{p});break;
            }
        }
        Check(Word(p+0x1c)==(n&4?u:0) && Word(p+0x20)==(n&8?sim:0) && Word(p+0x24)==n%5);
        Check(Word(p+0x28)==(n&16?P(&result):0) && Word(p+0x2c)==n/3%4 && Word(p+0x30)==(n&32?parent:0));
        if (!k) {
            Check(Word(p+0x34)==U(Waypoint(n)) && Byte(p+0x38)==bool(n&64));
            for (U j=0;j<3;++j) Check(Word(p+0x3c+j*4)==floats::Bits(Coordinate(n,j)));
        } else for (U j=0;j<9;++j) Check(Word(p+0x3c+j*4)==Cell(n,j));
        for (U j=k?2:0;j<3;++j) {
            U target=Link(n,j);
            Check(Word(p+(k?0x34:0x48+j*8))==(target?target+4:0));
        }
        Word(p+0x1c)=u;Word(u+0x318)=0x600020;Word(u+0x31c)=2;
        Call(Word(type+(n&2?0x50:0x5c)),{},{p});
        Check(Word(u+0x318)==(k?0x200020u:0x400020u) && Word(u+0x31c)==(k?2u:0u));
        for (auto& unit:units) Check(!Word(unit.Obj()+4));
    }
    void Save(FILE* file,U n) { Run(file,n,false); }
    void Load(FILE* file,U n) { Run(file,n,true); }
};
} // namespace ferryser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return ferryser::Cases<ferryser::Original>(argc,argv,"ferryser32.tmp");
}
