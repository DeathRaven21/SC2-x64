#include "ai_brain_lua.h"
#include "skirm_resource.h"
#include "unit_runtime.h"
#include "command_list.h"
#include "catalog_tree.h"
#include "statvalues.h"
#include "../skirmactions_fixture.h"

namespace skirmactions {
using namespace aibrain32;
struct Original {
    static inline Original* current=nullptr;
    U wakeTable[2]{0,P(reinterpret_cast<void*>(Wake))},wake=P(wakeTable),wakes=0;
    static void __thiscall Wake(void*) { ++current->wakes; }
    Trial trial;
    script32::State vm;
    Brain brain;
    rules32::Rules data{0x3c};
    category32::Category factories{};
    rulecatalog::Tree bases,flags;
    skirmres::Original global,local;
    U sim[0xb70/4]{},db[0xcd0/4]{},strategy[0xfc/4]{},initial[0xb8/4]{};
    U factory[0x80/4]{},entries[count]{},response[0x94/4]{},action[0x28/4]{},mutex[2]{};
    U unit[count][0x60/4]{},ability[count][0x300/4]{},info[count][0x38/4]{};
    unit32::Unit actors[count];
    cmdlist32::Immediate queues[count];

    static U __thiscall GetMutex(void*) { return P(current->mutex); }
    static U __thiscall Category(void*,const char* name) {
        Check(!std::strcmp(name,"EXPERIMENTALFACTORY"));
        return P(&current->factories);
    }
    static stats32::Text& Text(U p) { return *reinterpret_cast<stats32::Text*>(p); }
    explicit Original(Trial t) : trial(t) {
        current=this;
        blueprint32::Run(vm,init);
        blueprint32::Run(vm,"setup("+std::to_string(t.i)+")");
        brain.Attach(vm,"brain");
        sim[0x8dc/4]=P(vm.wrapper);
        sim[0x8cc/4]=P(&data);
        sim[0x920/4]=8;
        sim[0x9d0/4]=P(db);
        sim[0xae8/4]=sim[0xaec/4]=P(sim)+0xae8;
        Call(0xb7f3f0,{P(sim)+0x58});
        Check(Call(0x7eb8f0,{},{P(db),P(sim)})==P(db));
        brain.At(0xcc)=P(sim);
        brain.At(0xd4)=P(strategy);
        strategy[0x4c/4]=P(&brain);
        strategy[0x7c/4]=global.m;
        response[1]=P(&data);
        stats32::Init(Text(P(response)+8),"response");
        data.vt[55]=P(reinterpret_cast<void*>(GetMutex));
        data.vt[50]=P(reinterpret_cast<void*>(Category));
        action[0]=0x138ab04;
        action[1]=P(&brain);
        action[0x24/4]=P(response);
        factories.Init(); factories.helper=P(&data); factories.Add(37);
        bases.Add("INITIAL",initial);
        bases.Finish(P(strategy)+0x54);
        flags.Finish(P(strategy)+0x80);
        initial[0x44/4]=local.m;
        initial[0x38/4]=P(factory);
        factory[0x60/4]=P(entries);
        factory[0x64/4]=P(entries+count);
        for (auto* res:{&global,&local}) for (U r:{0,1})
            for (U key:{0,1}) res->Add(key,r,0,19);
        for (U j=0;j<count;++j) {
            const U a=actors[j].Obj();
            queues[j].unit=a;
            entries[j]=a+8;
            Word(a+0x1ac)=P(sim);
            Word(a+0x854)=P(&wake);
            Word(a+0x764)=t.Queue(j) ? P(queues+j):0;
            Word(a+0x198)=500+j;
            Word(a+0x18c)=U(t.Dead(j))<<8;
            Word(a+0x19c)=P(unit[j]);
            unit[j][0x5c/4]=t.Ordinal(j);
            stats32::Init(Text(P(ability[j])+0x64),t.Ability(j));
            ability[j][0x2b0/4]=Bits(1);
            Word(a+0x5b8)=P(info[j]);
            Word(a+0x5bc)=P(info[j])+0x38;
            info[j][0]=0x1361d10;
            info[j][1]=P(ability[j]);
            info[j][2]=~0u;
            info[j][3]=t.Cooldown(j)?0:~0u;
            info[j][4]=t.State(j);
            info[j][5]=t.Enabled(j);
        }
    }
    ~Original() {
        for (U j=0;j<count;++j) stats32::Take(Text(P(ability[j])+0x64));
        stats32::Take(Text(P(response)+8));
        factories.Reset();
        if (strategy[0x88/4]) {
            auto node=P(flags.head.parent);
            stats32::Take(Text(node+12));
            Call(0xbbc8a0,{},{node});
        }
        Call(0x7eb9a0,{},{P(db)});
        brain.At(0xd4)=0;
        current=nullptr;
    }
    void Apply(U kind,const char* key) {
        response[0x64/4]=kind;
        response[0x60/4]=trial.i%23==11;
        U table[5]{};
        if (key) Get(P(vm.wrapper),table,key);
        response[0x90/4]=key ? P(table):0;
        Call(0x934e20,{},{P(action)});
        if (key) Release(table);
        Check(!mutex[0] && vm.Top()==0);
    }
    void Dump() {
        std::printf("%s ",Result(vm).c_str());
        Value(strategy[0x88/4]);
        Check(strategy[0x88/4]==1 && !std::strcmp(Text(P(flags.head.parent)+12).c_str(),trial.Flag()));
        Value(Word(P(flags.head.parent)+0x28)&255);
        for (auto* res:{&global,&local}) for (U r:{0,1}) for (U key:{0,1}) {
            U b=res->Budget(r);
            for (U offset:{0x14,0x20}) {
                auto head=Word(b+offset+4);
                U node=Word(head);
                while (node!=head && Word(node+12)!=key) Call(0x959b30,{0,0,P(&node)});
                Check(node!=head);
                Value(Word(node+16));
            }
        }
        Value(wakes); Value(sim[0x9d8/4]); Value(db[3]);
        for (auto& q:queues) {
            Value(q.values.Size());
            if (!q.values.Size()) continue;
            U c=q.values.At(0);
            Value(Word(c+0x40)); Value(Word(c+0x98));
            Set(vm.Get(),reinterpret_cast<U*>(c+0x168),"issued");
            blueprint32::Run(vm,"assert(issued.AbilityId=='halfbake')");
            Call(0x7f3070,{0,c},{1});
        }
        Check(!db[3]);
    }
};
} // namespace skirmactions

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 1;
    script32::Runtime runtime;
    aibrain32::Setup();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    for (auto f:{0x106be30,0x1084240,0x1084260,0x107cb20,0x107cb40,0x107cb80,0x107cc50,
                0x10709f0,0x107cc70,0x107cc90,0x107ccb0,0xb661b0}) Call(f);
    int result=skirmactions::Cases<skirmactions::Original>(argc,argv);
    Call(0x109bca0); Call(0x109bc40); Call(0x109bbb0);
    return result;
}
