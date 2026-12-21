#include "recon_target_host.h"
#include "../neural_decision_fixture.h"

namespace decision {
using namespace platoon32;
struct Driver : reconTarget::Original {
    U state[0x1a8/4]{};
    Data data;
    static U __thiscall Parse(void* catalog,category32::Category* out,const char* text) {
        auto& self=*static_cast<Driver*>(porder::Original::current);
        U mask=self.data.Mask(text);
        out->Init();out->helper=P(catalog);
        for (U i=0;i<4;++i) if ((mask>>i)&1) out->Add(33+i);
        return P(out);
    }
    U& Var(U var) {
        U obj=Call(0x87a370,{0,0,0,0,0,sim},{var});
        return Word(Call(Word(Word(obj)+8),{0,obj}));
    }
    explicit Driver(Data d) : reconTarget::Original(d.Scene()),data(d) {
        rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        stats32::Init(At(P(brain)+0x5c),d.Victory());
        blueprint32::Run(vm,airOrder::script);
        scripttask32::Attach(vm,actor+8,"actor");
        Word(actor+0x738)=~0u;
        Word(root+0x40)=d.Type();
        *reinterpret_cast<unsigned char*>(platoon.Obj()+0x130)=d.Debug();
        Word(types[0].Obj()+0x260)=Bits(25.f);
        attacker[0x44/4]=slot;
        Word(slot+0x10c)=1;Word(slot+0xc4)=Bits(d.Range());
        Var(d.Air()?0x18e7b90:d.Naval()?0x18e7ea4:0x18e7cfc)=Bits(d.Cutoff());
        *reinterpret_cast<bool*>(&Var(0x18e7db0))=d.Random();
        *reinterpret_cast<bool*>(&Var(d.Air()?0x18e7c08:d.Naval()?0x18e7f1c:0x18e7d38))=d.Announce();
        Call(0x411510,{d.Seed(),0,P(rng)});
    }
    ~Driver() {
        Call(0x4fb400,{},{actor+8});
        stats32::Take(At(P(brain)+0x5c));
        for (U p=Word(sim+0x9fc);p!=Word(sim+0xa00);p+=4)
            if (U v=Word(p)) Call(Word(Word(v)),{0,v},{1});
        if (U p=Word(sim+0x9fc)) Call(0xbbc8a0,{},{p});
    }
    void Choose() {
        const char* argv[]={"scene",data.Option()};
        Word(0x16875a0)=2;Word(0x16875a4)=P(argv);
        task=P(state);
        Word(task+0x1c)=platoon.Obj();Word(task+0x20)=sim;
        Point p{8,4,8};
        std::memcpy(state+0x5c/4,&p,12);
        std::memcpy(state+0x68/4,&p,12);
        bool land=!data.Air() && !data.Naval();
        Word(task+0x74)=1;
        Word(task+(land?0xa0:0x9c))=Bits(37.5f);
        Word(task+(land?0xc8:0xc0))=~0u;
        auto& cat=*reinterpret_cast<Category*>(task+(data.Air()?0x158:land?0x140:0x130));
        Parse(&rules,&cat,data.Type()==22?"ESCAPEPOD, MOBILE AIR":
            land?"COMMAND, MOBILE -AIR, STRUCTURE":"COMMAND, MOBILE ENGINEER, MOBILE -AIR, STRUCTURE");
        float inputs[20]{};
        inputs[14]=data.Commander()?1.f:0.f;
        Word(task+(data.Air()?0x118:land?0x108:0xfc))=P(inputs);
        auto scores=data.Scores();
        U bytes=U(scores.size()*4);
        U begin=bytes?Call(0xefe00e,{},{bytes}):0;
        if (bytes) std::memcpy(reinterpret_cast<void*>(begin),scores.data(),bytes);
        U code=data.Air()?0x8e4440:land?0x8ec840:0x8f53e0;
        Value(CallSSE(code,{},{task,0,begin,begin+bytes,begin+bytes}));
        Value(Word(task+(land?0xc8:0xc0)));
        Value(*reinterpret_cast<unsigned char*>(task+(land?0x9a:0x96)));
        Value(Word(task+0x74)&255);
        U weak=Word(task+(land?0xa4:0xa0));
        Value(weak?Word(weak-4+0x198):0);
        Value(rng[624]);
        std::printf("[%s] ",At(platoon.Obj()+0x134).c_str());
        blueprint32::Run(vm,"result=tostring(actor.clears)");
        std::printf("clears=%s ",blueprint32::Result(vm).c_str());
        Call(0x630860,{task+(land?0xa4u:0xa0u),0,0,0,0});
        cat.Reset();
        Word(0x16875a0)=Word(0x16875a4)=0;
    }
};
} // namespace decision
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    spatial32::Prepare();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    for (unsigned f:{0x1082b20,0x1082c20,0x1082d90,0x1082e10,0x1082f10,0x1083080,0x1083180}) Call(f);
    int result=decision::Cases<decision::Driver>(argc>1?std::atoi(argv[1]):864);
    for (unsigned f:{0x10b5940,0x10b5860,0x10b56d0,0x10b55f0,0x10b5580,0x10b53f0,0x10b5310}) Call(f);
    porder::Finish();
    return result;
}
