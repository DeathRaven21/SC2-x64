#include "command_build.h"
#include "entity_set.h"
#include "../carrierser_fixture.h"

namespace cargoser {
using namespace carrierser;
using bvser32::Word;
using bvser32::Lookup;
using cmdlist32::Bind;
static U types[2],inner,pickups;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }

struct Original {
    unit32::Unit owner,passengers[crew];
    script32::State vm;
    cmdlist32::Command cmd;
    U raw[0xb70/4]{0x1381b24};
    U u=owner.Obj(),sim=P(raw),result=0;
    Original() {
        blueprint32::Run(vm,"carrier={}");
        blueprint32::Get(P(vm.wrapper),reinterpret_cast<U*>(u+0x28),"carrier");
        Word(u+0x1ac)=sim;
        for (auto& unit:passengers) Word(unit.Obj()+0x1ac)=sim;
    }
    ~Original() { Call(0x41f710,{0,u+0x28}); }
    static void Init() {
        cmdbuild32::Register();
        entityset32::Register();
        for (U f:{0xb5d550,0xb6fe20,0xb703a0,0x1067e10,0x1067e30,0x1067f30,0x1067f50,
                  0x1074720,0x1074740,0x1074780,0x10747a0,0x10747e0,0x1074800,0x1074840,0xb661b0}) Call(f);
        inner=Lookup(0x15501a4);
        Check(inner && Lookup(0x1546cf8) && Lookup(0x153fe38) && Lookup(0x1534684));
        auto info=bptest::Describe(0x1549730,12);
        pickups=bptest::Describe(0x1549798,16);
        Check(Word(info+28)==0x6fadc0 && Word(info+20)==0x6fadd0);
        Check(Word(pickups+28)==0x6fd3b0 && Word(pickups+20)==0x6fd590);
        bptest::ReleaseType(info);bptest::ReleaseType(pickups);
        constexpr U descriptors[]{0x1549750,0x1549774},sizes[]{0x88,0xb0};
        constexpr U load[]{0x6fb5a0,0x6fc960},save[]{0x6fb5b0,0x6fc970};
        for (U k=0;k<2;++k) {
            U type=types[k]=bptest::Describe(descriptors[k],sizes[k]);
            Check(Word(type+28)==load[k] && Word(type+20)==save[k]);
            Call(Word(type+0x50),{},{0});
            bptest::ReleaseType(type);
        }
    }
    static void Finish() {
        for (U f:{0x10a9e20,0x10a9dc0,0x10a9d60,0x10a9d30,0x10a9cd0,0x10a9ca0,0x10a9c40,
                  0x109d490,0x109d430,0x109d2e0,0x109d2d0}) Call(f);
        entityset32::Release();
        cmdbuild32::Finish();
    }
    template<class Archive> void Roots(Archive& a,bool reading) {
        Bind(a,reading,u,cmdqueue32::unitType);
        Bind(a,reading,sim,cmdbuild32::simType);
        Bind(a,reading,P(&result),cmdbuild32::resultType);
        Bind(a,reading,cmd.Addr(),cmdlist32::command);
        for (auto& passenger:passengers) Bind(a,reading,passenger.Obj(),cmdqueue32::unitType);
    }
    void Members(U set,U n,bool write) {
        if (write) {
            U index=Call(bvser32::Slot(inner,6),{0,inner});
            Call(bvser32::Slot(index,2),{0,index},{set+8,Count(n)});
            for (U i=0;i<Count(n);++i) Word(Word(set+8)+4*i)=passengers[Index(n,i)].Entity();
        }
        Check(Word(set)==set && Word(set+4)==set && Word(set+12)-Word(set+8)==4*Count(n));
        for (U i=0;i<Count(n);++i) Check(Word(Word(set+8)+4*i)==passengers[Index(n,i)].Entity());
    }
    void Selected(U v,U n,bool write) {
        U index=Call(bvser32::Slot(pickups,6),{0,pickups});
        if (write) Call(bvser32::Slot(index,2),{0,index},{v,n%13});
        Check(Call(bvser32::Slot(index,1),{0,index},{v})==n%13);
        if (write) bptest::Lexical(pickups,v);
        for (U i=0;i<n%13;++i) {
            U ref[2]{};
            Call(bvser32::Slot(index,0),{0,index},{P(ref),v,i});
            U item=ref[0],unit=(n+i)%5?passengers[Index(n,i)].Obj():0;
            Check(item==Word(v+4)+12*i && ref[1]==Lookup(0x1549730));
            if (write) {
                if (unit) Call(0x630860,{item,0,0,0,unit});
                Word(item+8)=floats::Bits(Component(n,i));
            }
            Check(Word(item)==(unit?unit+4:0) && Word(item+8)==floats::Bits(Component(n,i)));
        }
    }
    void Run(FILE* file,U n,bool read) {
        U k=n%2,type=types[k],storage[0xb0/4],ref[2]{};
        if (n&2) Call(Word(type+0x48),{},{P(ref)});
        else {
            std::memset(storage,n&8?0x55:0xaa,sizeof(storage));
            Call(Word(type+0x54),{},{P(ref),P(storage)});
            Check(ref[0]==P(storage));
        }
        U p=ref[0];
        Check(p && ref[1]==type && !Word(p+0x1c) && !Word(p+0x28));
        if (k) {
            Check(!Byte(p+0x54) && !Word(p+0xa8) && !Word(p+0xac));
            for (U i=0;i<9;++i) Check(!Word(p+0x30+4*i));
        } else {
            Check(!Word(p+0x34) && !Word(p+0x38) && !Word(p+0x3c));
            for (U i=0;i<6;++i) Check(!Word(p+0x68+4*i));
            Check(!Byte(p+0x80) && !Byte(p+0x81));
        }
        if (read) {
            bvser32::Reader a(file);
            Roots(a,true);
            if (n/3%3==2) {
                if (k) Call(0x6ffb20,{P(&a),0,0,0,0,p});
                else Call(0x6ff420,{P(&a),p});
            }
            else if (n/3%3) Call(Word(type+28),{},{P(&a),p,0,0});
            else a.Read(type,reinterpret_cast<void*>(p));
        } else {
            Word(p+0x1c)=n&2?u:0;Word(p+0x20)=n&4?sim:0;Word(p+0x24)=n%5;
            Word(p+0x28)=n&8?P(&result):0;Word(p+0x2c)=n/3%4;
            if (k) {
                for (U i=0;i<9;++i) Word(p+0x30+i*4)=Cell(n,i);
                Byte(p+0x54)=bool(n&16);
                Members(p+0x58,n,true);Members(p+0x80,n+11,true);
                if (n&32) Call(0x664000,{p+0xa8,cmd.Addr()});
            } else {
                Selected(p+0x30,n,true);Members(p+0x40,n,true);
                for (U i=0;i<3;++i) Word(p+0x68+i*4)=floats::Bits(Component(n,i));
                Word(p+0x74)=n%13;Word(p+0x78)=n%7;Word(p+0x7c)=U(Delay(n));
                Byte(p+0x80)=bool(n&16);Byte(p+0x81)=bool(n&32);
            }
            bvser32::Writer a(file);
            Roots(a,false);
            constexpr U direct[]{0x6ff550,0x6ffc50};
            if (n/3%3==2) Call(direct[k],{0,0,0,0,0,P(&a)},{p});
            else if (n/3%3) Call(Word(type+20),{},{P(&a),p,0,0});
            else a.Write(type,reinterpret_cast<void*>(p));
        }
        Check(Word(p+0x1c)==(n&2?u:0) && Word(p+0x20)==(n&4?sim:0));
        Check(Word(p+0x24)==(k && read && n%5==2?1:n%5));
        Check(Word(p+0x28)==(n&8?P(&result):0) && Word(p+0x2c)==n/3%4);
        if (k) {
            for (U i=0;i<9;++i) Check(Word(p+0x30+i*4)==Cell(n,i));
            Check(Byte(p+0x54)==bool(n&16) && Word(p+0xa8)==(n&32?cmd.Addr()+4:0));
            Members(p+0x58,n,false);Members(p+0x80,n+11,false);
        } else {
            Selected(p+0x30,n,false);Members(p+0x40,n,false);
            for (U i=0;i<3;++i) Check(Word(p+0x68+i*4)==floats::Bits(Component(n,i)));
            Check(Word(p+0x74)==n%13 && Word(p+0x78)==n%7 && Word(p+0x7c)==U(Delay(n)));
            Check(Byte(p+0x80)==bool(n&16) && Byte(p+0x81)==bool(n&32));
        }
        Word(p+0x1c)=u;Word(p+0x28)=P(&result);result=0;
        Call(Word(type+(n&2?0x50:0x5c)),{},{p});
        Check(!cmd.head && result==(k?0u:n&32?1u:2u));
        for (auto& passenger:passengers) Check(!Word(passenger.Obj()+4));
    }
    void Save(FILE* file,U n) { Run(file,n,false); }
    void Load(FILE* file,U n) { Run(file,n,true); }
};
} // namespace cargoser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return cargoser::Cases<cargoser::Original>(argc,argv,"cargoser32.tmp");
}
