#include "ai_brain_lua.h"
#include "unit_runtime.h"
#include "sim_spawn.h"
#include "sim_unit_map.h"
#include "../sim_spawn.h"

namespace spawntest {
using namespace aibrain32;
using spawn32::Capture;
struct Original {
    script32::State vm;
    Sim sim;
    Brain self;
    U army[0x310/4]{0x137c9bc};
    unitmap32::DB<count> db;
    U bp[count+1][0x654/4]{};
    unit32::Unit units[count];
    Original() {
        Apply(vm);
        blueprint32::Run(vm,init);
        self.Attach(vm,"brain");
        self.At(0x34)=P(army);
        self.At(0xcc)=P(&sim);
        army[2]=armyIndex;
        army[0x268/4]=P(&sim);
        army[0x26c/4]=P(&self);
        sim.data[0x9cc/4]=P(&db);
        for (U j=0;j<count;++j) {
            db.nodes[j].key=Word(units[j].Obj()+0x198)=Id(j);
            db.nodes[j].value=units[j].Entity();
            Word(units[j].Obj()+0x19c)=P(bp[j]);
        }
        Capture::Install();
    }
    void Step(U i,const Input& in) {
        for (U j=0;j<=count;++j) {
            bp[j][0x650/4]=Bits(Cost(i,j));
            if (j<count) Word(units[j].Obj()+0x31c)=Skip(i,j) ? 256:0;
        }
        Call(0x80b760,{0,P(army)},{Bits(in.cap)});
        Call(0x80b790,{0,P(army)},{in.ignore});
        auto Float=[&](U fn) { return reinterpret_cast<float(__thiscall*)(void*)>(fn)(army); };
        float cap=Float(0x80b750),used=Float(0x80b7b0);
        bool ignore=Call(0x80b780,{0,P(army)})&255;
        U builder=in.builder ? units[1].Obj():0;
        U value[5]{},prev[5]{};
        if (in.data) Get(P(vm.wrapper),value,"data");
        spawn32::Creation c{};
        // Supply a separate predecessor for the by-value temporary. The
        // original unlinks that temporary after rooting its own copy.
        Check(Call(0x63d6e0,{P(in.pose),P(army),0,0,P(&c)},
            {P(bp[count]),U(in.mode),builder,in.flag,value[0],value[1],value[2],0,P(prev)})==P(&c));
        if (in.data) Release(value);
        Check(c.army==P(army) && c.bp==P(bp[count]) && c.builder==builder);
        if (c.data[0]) Set(vm.Get(),c.data,"value");
        U result=Call(0x87bd40,{0,0,0,0,P(&c)},{in.notify});
        Check(result==Capture::allocated);
        if (result) Check(!std::memcmp(&c,&Capture::last,sizeof c));
        blueprint32::Run(vm,"inspect(value) value=nil");
        Show(i,cap,ignore,used,c.pose,c.flag24,c.flag25,c.mode,c.builder,c.flag30,c.data[0],
             Capture::calls,result,Result(vm));
        Call(0x642280,{P(&c)});
        Check(!c.data[0] && !vm.Top());
        if (in.data) Get(P(vm.wrapper),value,"data");
        Check(Call(0x6bed30,{P(in.pose+4),P(army),0,0,P(&c)},
            {P(bp[count]),U(in.mode),builder,in.flag,value[0],value[1],value[2],0,P(prev)})==P(&c));
        if (in.data) Release(value);
        Check(c.army==P(army) && c.bp==P(bp[count]) && c.builder==builder);
        if (c.data[0]) Set(vm.Get(),c.data,"value");
        blueprint32::Run(vm,"inspect(value) value=nil");
        Show(i,cap,ignore,used,c.pose,c.flag24,c.flag25,c.mode,c.builder,c.flag30,c.data[0],
             Capture::calls,result,Result(vm));
        Call(0x642280,{P(&c)});
        Check(!c.data[0] && !vm.Top());
        Capture::Reset();
    }
};
} // namespace spawntest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    return spawntest::RunCases<spawntest::Original>(argc,argv);
}
