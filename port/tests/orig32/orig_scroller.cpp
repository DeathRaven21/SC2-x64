#include "unit_runtime.h"
#include "vector_unwind.h"
#include "vector_length.h"
#include "taskcounts.h"
#include "blueprint_types.h"
#include "../scroller_fixture.h"

namespace scrollers {
using namespace bvser32;
static void Storage() {
    vector32::Cleanup(0x8af780,{0x8af80f});
    vector32::Cleanup(0x8aeb50,{0x8aec36});
    for (U count:{0u,1u,2u,17u,64u}) {
        U entries[4]{};
        Check((Call(0x763c00,{count,0,0,0,0,P(entries)})&255)==1);
        Check(entries[1]==entries[2] && entries[3]-entries[1]==44*count);
        Call(0x763c50,{0,0,0,0,P(entries)});
        Check(!entries[1] && !entries[2] && !entries[3]);
        Call(0x763c50,{0,0,0,0,P(entries)});
    }
    U controller[5]{},item[11]{};
    for (U i=0;i<64;++i) {
        item[0]=(17*i)%47;
        Call(0x8adbb0,{0,0,0,0,P(controller),P(item)});
        std::printf(" %u.%u",(controller[3]-controller[2])/44,(controller[4]-controller[2])/44);
    }
    std::puts("");
    Call(0x763c50,{0,0,0,0,P(controller+1)});
}
struct Original {
    unit32::Unit unit;
    unit32::Entity actor;
    U controller[5]{},record,type,vector,index,entity,unitType;

    Original() {
        Redirect(); taskcounts32::Prepare();
        unit32::RegisterUnits();
        for (U f:{0x8ae270,0x8ad540,0x8ae7c0,0x8ad570,
                  0x8ae2d0,0x8ad810,0x8ae830,0x8ad840,
                  0x8ad9d0,0x8ada00,0x8ae330,0x8ada30,
                  0x8ae0f0,0x8ae120,0x8ae5b0,0x8ae150}) Call(f);
        for (U f:{0x1081150,0x1081170,0x10811b0,0x10811d0,0x1081210,0x1081230,
                  0x1081270,0x1081290,0x10812d0,0xb661b0}) Call(f);
        entity=Lookup(0x1543018);unitType=Lookup(0x1541984);
        bptest::Describe(0x155f410,4);
        bptest::Describe(0x155f430,4);
        record=bptest::Describe(0x155f450,44);
        type=bptest::Describe(0x154e1fc,20);
        vector=bptest::Describe(0x155f470,16);
        index=Call(Slot(vector,6),{0,vector});
        for (auto t:{record,type,vector}) bptest::ReleaseType(t);
        U methods[25]{};
        Call(0x8ae560,{P(methods)});Call(0x8aeaa0,{P(methods)});
        Check(!std::memcmp(methods+18,reinterpret_cast<void*>(type+0x48),24));
        Check(Call(0x8aeb30)==record && Call(0x8b02a0)==vector);
        for (U f:{0x8aeaf0,0x8aeb10}) {
            U t=Call(f);
            std::printf("%s",reinterpret_cast<const char*>(Word(t+0x64)));
            for (U p=Word(t+0x6c);p<Word(t+0x70);p+=8)
                std::printf(" %d:%s",int(Word(p)),reinterpret_cast<const char*>(Word(p+4)));
            std::puts("");
            for (U form:{0u,1u}) {
                U temp[30]{};
                Call(0x41f430,{},{P(temp)});
                temp[0]=Word(t);
                Call(Slot(t,9),{0,P(temp)});
                if (form) Call(Slot(t,2),{0,P(temp)},{0});
                else Call(f==0x8aeaf0?0x8ad380:0x8ad650,{0,0,0,0,P(temp)});
            }
        }
        U ref[2]{};
        Call(Word(type+0x48),{},{P(ref)});
        Check(ref[1]==type && !Word(ref[0]));
        Call(Word(type+0x50),{},{ref[0]});
        Call(Word(type+0x54),{},{P(ref),P(controller)});
        Check(ref[0]==P(controller) && ref[1]==type);
        for (U t:{record,type,vector}) {
            U temp[26]{};
            Call(0xb5cb00,{0,P(temp)});
            temp[0]=Word(t);
            Call(Slot(t,9),{0,P(temp)});
            Call(t==record?0x8ad950:t==type?0x8adb60:0x8af590,{0,0,0,0,P(temp)});
        }
        for (U e:{unit.Entity(),actor.Obj()}) Check(Call(0x609c40,{e+0x108})==e+0x108);
    }
    ~Original() {
        for (U e:{unit.Entity(),actor.Obj()}) Call(0x612780,{0,0,0,0,e+0x108});
        Call(Word(type+0x5c),{},{P(controller)});
        for (U f:{0x10b3140,0x10b3110,0x10b30e0,0x10b3080,0x10b3050,0x10b2ff0,
                  0x10b2fc0,0x10b2fb0,0x10b2f80,0x10b2f70}) Call(f);
    }
    U Object(U i) { return i%9==0 ? 0 : (i%2 ? unit.Entity() : actor.Obj()); }
    void Bind(U archive,bool reading) {
        for (U i:{0u,1u}) {
            U ref[2]{i?actor.Obj():unit.Obj(),i?entity:unitType};
            if (reading) Call(0xb668c0,{0,0,0,0,0,archive},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,archive});
        }
    }
    U At(U j) {
        U ref[2]{};
        Call(Slot(index,0),{0,index},{P(ref),P(controller+1),j});
        Check(ref[1]==record && ref[0]==controller[2]+44*j);
        return ref[0];
    }
    void Save(FILE* f,U n) {
        Writer a(f);
        Bind(P(&a),false);
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            Call(Slot(index,2),{0,index},{P(controller+1),0});
            Call(Slot(index,2),{0,index},{P(controller+1),Count(i)});
            controller[0]=Object(i);
            for (U j=0;j<Count(i);++j) {
                auto* p=reinterpret_cast<void*>(At(j));
                Record().Expect(p);
                Record r(i,j);
                std::memcpy(p,&r,41);
            }
            a.Write(type,controller);
            if (i<8 && Count(i)) {
                U item=At(0);
                auto write=[&](U method,U adapter,U obj) {
                    if (i%2) Call(method,{0,0,0,0,0,P(&a)},{obj,0});
                    else Call(adapter,{},{P(&a),obj,0});
                };
                write(0x8afa40,0x8afe80,item+8);
                write(0x8afa80,0x8afef0,item+4);
                write(0x8af460,0x8af6e0,item);
                write(0x8b0140,0x8b0260,P(controller+1));
                Call(i%2?0x8af380:0x8afad0,{P(&a),P(controller)});
            }
        }
    }
    void Load(FILE* f,U n) {
        Reader a(f);
        Bind(P(&a),true);
        U assigned[4]{};
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            a.Read(type,controller);
            if (i<8 && Count(i)) {
                Record item;
                auto read=[&](U method,U adapter,U obj) {
                    if (i%2) Call(method,{P(&a)},{obj,0});
                    else Call(adapter,{0,0,0,0,P(&a)},{obj,0});
                };
                read(0x8af9c0,0x8afe50,P(&item.type));
                read(0x8afa00,0x8afec0,P(&item.axis));
                Check(U(item.type)==Word(At(0)+8) && U(item.axis)==Word(At(0)+4));
                read(0x8af410,0x8af6b0,P(&item));
                Record(i,0).Expect(&item);
                read(0x8b0100,0x8b0230,P(controller+1));
                Check(Call(0x8ae6c0,{P(controller+1)})==Count(i));
                Call(i%2?0x8af370:0x8afac0,{P(&a),P(controller)});
            }
            U copy[4]{};
            Call(0x8af780,{0,P(controller+1)},{P(copy)});
            Call(0x8af830,{P(assigned),0,0,0,P(copy)});
            Call(0x8af830,{P(assigned),0,0,0,P(assigned)});
            Check(Call(0x8ae6c0,{P(assigned)})==Count(i));
            Check(Call(0x8ae610,{0,P(assigned)})>=Count(i));
            U begin=0,end=0,current=0;
            Call(i%2?0x8ae180:0x8af980,{P(&begin),P(assigned)});
            Call(i%2?0x8ae190:0x8af990,{P(&end),P(assigned)});
            Call(0x8aeab0,{P(&current),begin});
            for (U j=0;j<Count(i);++j) {
                U pos=0;
                Check(Call(0x8ae5a0,{P(&current),0,P(&end)})!=0);
                Check(Call(j%2?0x8ae6e0:0x8aecb0,{j,P(assigned)})==current);
                if (j%2) Call(0x8ae590,{P(&pos),0,P(&current)});
                else { pos=current;Call(0x8aead0,{P(&current)}); }
                Record(i,j).Expect(reinterpret_cast<void*>(Call(j%2?0x8ae580:0x8aeac0,{P(&pos)})));
            }
            Check(Call(0x8aeae0,{P(&current),0,P(&end)})!=0);
            Call(0x8af9a0,{P(copy)});
            Check(copy[1]==copy[2]);
            if (copy[1]) Call(0xbbc8a0,{},{copy[1]});
            Check(controller[0]==Object(i) && Call(Slot(index,1),{0,index},{P(controller+1)})==Count(i));
            bptest::Lexical(vector,P(controller+1));
            for (U j=0;j<Count(i);++j) Record(i,j).Expect(reinterpret_cast<void*>(At(j)));
            if (!controller[0]) controller[0]=actor.Obj();
            Exercise(*this,i);
        }
        if (assigned[1]) Call(0xbbc8a0,{},{assigned[1]});
    }
    void Add(const Record& r) { Call(0x8adbb0,{0,0,0,0,P(controller),P(&r)}); }
    void Remove(U i) { Call(0x8adbf0,{0,0,P(controller),0,i}); }
    void Setup(U i,const Poses& poses) {
        U e=controller[0];
        Call(0x612780,{0,0,0,0,e+0x108});
        std::memcpy(reinterpret_cast<void*>(e+0x98),poses.pose,56);
        Call(0x761000,{e,0,0,0,0,i%7},{i%5,0x3fc00000});
        Call(0x7610e0,{e,0,0,0,0,i%7},{i%5,0xc0500000});
        Call(0x7611d0,{e,0,0,0,0,i%7},{i%5,0x40000000});
        if (i%3) Call(0x7612a0,{e,0,0,0,0,i%7},{i%5});
    }
    void Step() { Call(0x8adc20,{},{P(controller)}); }
    void State() {
        for (U p=controller[2];p!=controller[3];p+=44) Trace(reinterpret_cast<void*>(p),41);
        U v=controller[0]+0x108;
        Trace(reinterpret_cast<void*>(Word(v)),Word(v+4)-Word(v));
    }
};
} // namespace scrollers

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scrollers::Storage();
    int rc=anires::Run<scrollers::Original>(argc>1 ? std::atoi(argv[1]) : 512,"scroller32.tmp");
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
    Call(0x765070);
    if (!vector32::captured) std::abort();
    return rc;
}
