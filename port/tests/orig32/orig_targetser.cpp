#include "command_list.h"
#include "unit_runtime.h"
#include "taskcounts.h"
#include "../targetser_fixture.h"

namespace targetser {
using namespace bvser32;
static U target,kind,unitType,entityType;
struct Original {
    unit32::Unit unit;
    unit32::Entity entity;
    U value[8]{};
    bool liveUnit=true,liveEntity=true;

    Original() {
        for (U p:{unit.Entity(),entity.Obj()}) Call(0x4fb060,{},{p});
        unit32::SetupEntity(unit.Entity(),true);
        unit32::SetupEntity(entity.Obj());
    }
    ~Original() {
        if (liveUnit) Drop(true);
        if (liveEntity) Drop(false);
        Check(!value[1]);
    }
    static void Init() {
        Redirect();
        taskcounts32::Prepare();
        unit32::RegisterUnits();
        for (U f:{0x106fe10,0x106fe30,0x106fe70,0x106fe90,0xb661b0}) Call(f);
        unitType=Lookup(0x1541984);
        entityType=Lookup(0x1543018);
        kind=bptest::Describe(0x1546244,4);
        target=bptest::Describe(0x15460bc,0x20);
        Check(Call(0x6a1d80)==kind);
        std::printf("%s",reinterpret_cast<const char*>(Word(kind+0x64)));
        for (U p=Word(kind+0x6c);p!=Word(kind+0x70);p+=8)
            std::printf(" %d=%s",int(Word(p)),reinterpret_cast<const char*>(Word(p+4)));
        std::puts("");
    }
    static void Finish() {
        U temp[30]{};
        Call(0x41f430,{},{P(temp)});
        temp[0]=Word(kind);
        Call(Slot(kind,9),{0,P(temp)});
        Check(temp[2]==4 && temp[28]-temp[27]==24);
        Call(Slot(kind,2),{0,P(temp)},{0});
        bptest::ReleaseType(target);
        for (U f:{0x10a7720,0x10a76c0,0x10a7690,0x10a7680}) Call(f);
    }
    void Assign(const Sample& s) {
        value[0]=s.type;
        U ref[2]{};
        for (U p:{0u,P(value)}) {
            Call(0x6a1dc0,{},{P(ref),p});
            Check(ref[0]==p && ref[1]==kind);
        }
        Call(0x664000,{P(value+1),!s.entity?0:s.entity==1?unit.Entity():entity.Obj()});
        std::memcpy(value+3,s.point,12);
        value[6]=s.bone;
        value[7]=s.mobile;
    }
    void Trace() {
        auto p=value[1]?value[1]-4:0;
        Check(!p || p==unit.Entity() || p==entity.Obj());
        Report(value[0],!p?0:p==unit.Entity()?1:2,value+3,value[6],value[7]&255);
        if (liveUnit) Show(bool(Word(unit.Entity()+4)));
        if (liveEntity) Show(bool(Word(entity.Obj()+4)));
    }
    template<class A> void Bind(A& a,bool reading) {
        cmdlist32::Bind(a,reading,unit.Obj(),unitType);
        cmdlist32::Bind(a,reading,entity.Obj(),entityType);
    }
    void Save(FILE* f,U mode) {
        Writer w(f);
        Bind(w,false);
        if (mode==0) w.Write(target,value);
        if (mode==1) Call(value[7]?0x6a1db0:0x6a2000,{P(value),0,0,0,0,P(&w)});
        if (mode==2) Call(0x6a20e0,{0,0,0,0,0,P(&w)},{P(value)});
        if (mode==0) w.Write(kind,value);
        if (mode==1) Check(Call(0x6a2200,{0,0,0,0,0,P(&w)},{P(value),0})==P(&w));
        if (mode==2) Call(0x6a2270,{},{P(&w),P(value),0});
    }
    void Load(FILE* f,U mode) {
        Reader r(f);
        Bind(r,true);
        if (mode==0) r.Read(target,value);
        if (mode==1) Call(value[7]?0x6a1da0:0x6a1ff0,{P(&r),P(value)});
        if (mode==2) Call(0x6a2010,{P(&r),P(value)});
        U t=0;
        if (mode==0) r.Read(kind,&t);
        if (mode==1) Check(Call(0x6a21c0,{P(&r)},{P(&t),0})==P(&r));
        if (mode==2) Call(0x6a2240,{kind,0,0,0,P(&r)},{P(&t),0});
        Check(t==value[0]);
    }
    void Drop(bool first) {
        Call(0x4fb400,{},{first?unit.Entity():entity.Obj()});
        (first?liveUnit:liveEntity)=false;
    }
};
} // namespace targetser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return targetser::Cases<targetser::Original>(argc>1?std::atoi(argv[1]):512,"targetser32.tmp");
}
