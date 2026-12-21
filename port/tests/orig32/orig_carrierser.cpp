#include "command_build.h"
#include "entity_set.h"
#include "../carrierser_fixture.h"

namespace carrierser {
using bvser32::Word;
using bvser32::Lookup;
using cmdlist32::Bind;
static U types[3],inner;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Transport {
    U* table;
    unsigned resets=0;
    static void __thiscall Reset(Transport* self) { ++self->resets; }
    Transport() {
        static U vt[36]{};
        vt[35]=P(reinterpret_cast<void*>(Reset));table=vt;
    }
};

struct Original {
    unit32::Unit owner,passengers[crew];
    script32::State vm;
    Transport transport;
    U raw[0xb70/4]{0x1381b24};
    U u=owner.Obj(),sim=P(raw),result=0;
    Original() {
        blueprint32::Run(vm,"carrier={}");
        blueprint32::Get(P(vm.wrapper),reinterpret_cast<U*>(u+0x28),"carrier");
        Word(u+0x1ac)=sim;Word(u+0x864)=P(&transport);
        for (auto& unit:passengers) Word(unit.Obj()+0x1ac)=sim;
    }
    ~Original() { Call(0x41f710,{0,u+0x28}); }
    static void Init() {
        cmdbuild32::Register();
        entityset32::Register();
        for (U f:{0xb5d550,0xb6fe20,0xb703a0,0x1067e10,0x1067e30,0x1067f30,0x1067f50,
                  0x1071970,0x1071990,0x10719d0,0x10719f0,0x1071a30,0x1071a50,0xb661b0}) Call(f);
        inner=Lookup(0x15501a4);
        Check(inner && Lookup(0x1546cf8) && Lookup(0x153fe38) && Lookup(0x1534684));
        constexpr U descriptors[]{0x1547f80,0x1547fa8,0x1547fcc},sizes[]{0x60,0x68,0x80};
        constexpr U load[]{0x6d10c0,0x6d1a70,0x6d2440},save[]{0x6d10d0,0x6d1a80,0x6d2450};
        for (U k=0;k<3;++k) {
            U type=types[k]=bptest::Describe(descriptors[k],sizes[k]);
            Check(Word(type+28)==load[k] && Word(type+20)==save[k]);
            Call(Word(type+0x50),{},{0});
            bptest::ReleaseType(type);
        }
    }
    static void Finish() {
        for (U f:{0x10a8c90,0x10a8c30,0x10a8c00,0x10a8ba0,0x10a8b70,0x10a8b10,
                  0x109d490,0x109d430,0x109d2e0,0x109d2d0}) Call(f);
        entityset32::Release();
        cmdbuild32::Finish();
    }
    template<class Archive> void Roots(Archive& a,bool reading) {
        Bind(a,reading,u,cmdqueue32::unitType);
        Bind(a,reading,sim,cmdbuild32::simType);
        Bind(a,reading,P(&result),cmdbuild32::resultType);
        for (auto& passenger:passengers) Bind(a,reading,passenger.Obj(),cmdqueue32::unitType);
    }
    void Run(FILE* file,U n,bool read) {
        U k=n%3,type=types[k],storage[0x80/4],ref[2]{};
        if (n&1) Call(Word(type+0x48),{},{P(ref)});
        else {
            std::memset(storage,n&8?0x55:0xaa,sizeof(storage));
            Call(Word(type+0x54),{},{P(ref),P(storage)});
            Check(ref[0]==P(storage));
        }
        U p=ref[0],set=p+(k?0x58:0x38),flag=p+(k==0?0x30:k==1?0x38:0x54);
        Check(p && ref[1]==type && !Word(p+0x1c) && !Word(p+0x28) && !Byte(flag));
        U carrier=n&32?passengers[n%crew].Obj():0;
        if (k==1) {
            Check(!Word(p+0x30) && !Word(p+0x34));
            for (U i=0;i<11;++i) Check(!Word(p+0x3c+4*i));
        } else {
            Check(Word(set)==set && Word(set+4)==set && Word(set+8)==set+24 && Word(set+12)==set+24);
            if (k==2) for (U i=0;i<9;++i) Check(!Word(p+0x30+i*4));
        }
        if (read) {
            bvser32::Reader a(file);
            Roots(a,true);
            constexpr U direct[]{0x6d3340,0x6d3460,0x6d3700};
            if (n/3%3==2) Call(direct[k],{P(&a),p});
            else if (n/3%3) Call(Word(type+28),{},{P(&a),p,0,0});
            else a.Read(type,reinterpret_cast<void*>(p));
        } else {
            Word(p+0x1c)=n&2?u:0;Word(p+0x20)=n&4?sim:0;Word(p+0x24)=n%5;
            Word(p+0x28)=n&8?P(&result):0;Word(p+0x2c)=n/3%4;
            Byte(flag)=bool(n&16);
            if (k==1) {
                if (carrier) Call(0x630860,{p+0x30,0,0,0,carrier});
                Word(p+0x3c)=U(Delay(n));
                for (U i=0;i<10;++i) Word(p+0x40+i*4)=floats::Bits(Component(n,i));
            } else {
                if (k==2) for (U i=0;i<9;++i) Word(p+0x30+i*4)=Cell(n,i);
                U index=Call(bvser32::Slot(inner,6),{0,inner});
                Call(bvser32::Slot(index,2),{0,index},{set+8,Count(n)});
                for (U i=0;i<Count(n);++i) Word(Word(set+8)+4*i)=passengers[Index(n,i)].Entity();
            }
            bvser32::Writer a(file);
            Roots(a,false);
            constexpr U direct[]{0x6d33d0,0x6d35a0,0x6d37c0};
            if (n/3%3==2) Call(direct[k],{0,0,0,0,0,P(&a)},{p});
            else if (n/3%3) Call(Word(type+20),{},{P(&a),p,0,0});
            else a.Write(type,reinterpret_cast<void*>(p));
        }
        Check(Word(p+0x1c)==(n&2?u:0) && Word(p+0x20)==(n&4?sim:0) && Word(p+0x24)==n%5);
        Check(Word(p+0x28)==(n&8?P(&result):0) && Word(p+0x2c)==n/3%4 && Byte(flag)==bool(n&16));
        if (k==1) {
            Check(Word(p+0x30)==(carrier?carrier+4:0) && Word(p+0x3c)==U(Delay(n)));
            for (U i=0;i<10;++i) Check(Word(p+0x40+i*4)==floats::Bits(Component(n,i)));
            Byte(flag)=1;
        } else {
            if (k==2) for (U i=0;i<9;++i) Check(Word(p+0x30+i*4)==Cell(n,i));
            Check(Word(set)==set && Word(set+4)==set && Word(set+12)-Word(set+8)==4*Count(n));
            for (U i=0;i<Count(n);++i) Check(Word(Word(set+8)+4*i)==passengers[Index(n,i)].Entity());
        }
        Word(p+0x1c)=u;Word(p+0x28)=P(&result);result=transport.resets=0;
        Call(Word(type+(n&1?0x50:0x5c)),{},{p});
        Check(result==(k==2?0u:k==1 || (n&16)?1u:2u) && transport.resets==U(k==0));
        for (auto& passenger:passengers) Check(!Word(passenger.Obj()+4));
    }
    void Save(FILE* file,U n) { Run(file,n,false); }
    void Load(FILE* file,U n) { Run(file,n,true); }
};
} // namespace carrierser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return carrierser::Cases<carrierser::Original>(argc,argv,"carrierser32.tmp");
}
