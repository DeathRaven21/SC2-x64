#include "platoon_action_lua.h"
#include "../platoon_ability_fixture.h"

namespace pability {
struct Driver : Original {
    cmdlist32::Immediate urgent[N];
    U abilities[N][2][0x38/4]{};
    U blueprint[0x300/4]{},other[0x300/4]{};
    explicit Driver(Scenario s) : Original(s.Seed()) {
        Word(sim+0x920)=s.Tick();
        auto bp=P(blueprint);
        Word(P(other)+0x7c)=15;platoon32::Assign(P(other)+0x64,"other");
        Word(bp+0x7c)=15;
        platoon32::Assign(bp+0x64,s.Id());
        Word(bp+0x2a4)=s.Toggle();
        Word(bp+0x2ac)=Bits(.5f);
        Word(bp+0x2b0)=Bits(1.f);
        for (int i=0;i<s.Members();++i) {
            auto u=units[i].Obj(),info=P(abilities[i]+1);
            Word(u+0x18c)=s.Dead(i)?256:0;
            Word(u+0x5b8)=P(abilities[i]);Word(u+0x5bc)=P(abilities[i]+2);
            Word(info)=0x1361d10;
            Word(P(abilities[i])+4)=P(other);
            Word(info+4)=s.Missing(i)?P(other):bp;
            Word(info+8)=s.Activation(i);Word(info+12)=s.Cooldown(i);
            Word(info+16)=s.State(i);Word(info+20)=s.Enabled(i);
            if (s.HasQueue(i)) Word(u+0x764)=P(urgent+i);
            urgent[i].unit=u;
            Word(u+0x854)=P(&dispatch);
            Call(0x8421d0,{0,0,0,0,0,U(i+1)},{platoon.Obj(),u});
        }
    }
    ~Driver() {
        if (Word(P(blueprint)+0x7c)>=16) Call(0xbbc8a0,{},{Word(P(blueprint)+0x68)});
    }
    void Issue(int op,Scenario s) {
        cmdlist32::Vector result{};
        auto p=s.Goal();
        U id[7]{},target[8]{};
        id[6]=15;
        platoon32::Assign(P(id),s.Id());
        if (op==1) {
            switch (s.Kind()) {
            case 0: Call(0x6a0b70,{P(target),P(&p)}); break;
            case 1: Call(0x6574d0,{0,units[N-1].Entity()},{P(target)}); break;
            case 2: target[0]=1; break;
            }
        }
        U args[]={platoon.Obj(),P(&result),id[0],id[1],id[2],id[3],id[4],id[5],id[6],op==1?P(target):P(&p)};
        if (op>=3) {
            for (int i=0;i<s.Members();++i) abilities[i][1][5]|=U(s.Active(i))<<8;
            args[9]=op==4;
        }
        Regs regs{};
        call_orig(op==0?0x8482c0:op==1?0x848580:op==2?0x8488b0:0x847fd0,&regs,args,op?10:9);
        Check(regs.eax==P(&result));
        if (op==1) Call(0x664000,{P(target+1),0});
        Value(result.Size());
        Trace(result.Size()?result.At(0):0);
        if (result.Size()) Check(!result.At(0));
        Call(0x65a090,{0,0,0,0,P(&result)});
    }
    void IssueScript(int op,Scenario s) {
        platoonactions32::Script script(*this);
        if (op>=3)
            for (int i=0;i<s.Members();++i) abilities[i][1][5]|=U(s.Active(i))<<8;
        script.Run(ScriptCall(op,s));
        U c=0;
        for (auto& q:urgent) if (q.values.Size()) c=q.values.At(0);
        Trace(c);
    }
    void Trace(U c) {
        Value(wakes);Value(Word(db+12));
        for (auto& q:urgent) {
            Value(q.values.Size());
            if (q.values.Size()) Check(q.values.At(0)==c);
        }
        if (c) {
            Value(Word(c+0x40));
            for (U k=0x98;k<0xb0;k+=4) Value(Word(c+k));
            for (U it=Word(c+0x100);it!=Word(c+0x104);it+=4) Value(Word(Word(it)+0x190));
            blueprint32::Set(vm.Get(),reinterpret_cast<U*>(c+0x168),"data");
            blueprint32::Run(vm,"result=data.AbilityId");
            std::printf("%s ",blueprint32::Result(vm).c_str());
            Call(0x7f3070,{0,c},{1});
        }
        Check(!vm.Top() && !Word(db+12));
    }
};
} // namespace pability
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    platoonactions32::Prepare({0x107f040,0x107f050,0x107f060,0x107f070,0x107f080,0x107f090,
                               0x107f0a0,0x107f0b0,0x107f0c0,0x107f0d0,0x107f0e0,0x107f0f0,
                               0x107f100,0x107f110,0x107f120,0x107f130});
    int result=pability::Cases<pability::Driver>(argc>1?std::atoi(argv[1]):768);
    porder::Finish();
    return result;
}
