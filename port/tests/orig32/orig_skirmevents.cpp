#include "ai_brain_lua.h"
#include "skirmish_types.h"
#include "skirm_resource.h"
#include "unit_runtime.h"
#include "influence_map.h"
#include "statvalues.h"
#include "catalog_tree.h"
#include "../skirmevents_fixture.h"

namespace skirmevents {
using namespace aibrain32;
struct Original {
    static inline Original* current=nullptr;
    Trial trial;
    script32::State vm;
    Sim sim;
    Brain brain;
    skirmres::Original budget;
    unit32::Unit troop;
    U bp[0x60/4]{},enemy[4]{},blip[0x780/4]{},perArmy[0x34/4]{};
    U heights[3]{0,129,129},terrain[6]{P(heights),0,0,0,128,128};
    U army[0x320/4]{0x137c9bc},armies[4]{},strategy[0xfc/4]{},stage[5]{};
    influence32::Map inf;
    rulecatalog::Tree catalog;
    U index[3]{},response[2][0x94/4]{},raw[0x5c/4]{};
    skirmish32::Event spec[Limit]{};
    stats32::Text keys[2]{};
    U prev=0;

    static U __thiscall Responses(void*) { return P(current->index); }
    static U __thiscall Parse(void* rules,category32::Category* cat,const char* key) {
        Check(!std::strcmp(key,"LAND"));
        cat->Init();
        cat->helper=P(rules);
        cat->Add(37);
        return P(cat);
    }
    explicit Original(Trial t) : trial(t) {
        current=this;
        Apply(vm);
        blueprint32::Run(vm,init);
        brain.Attach(vm,"brain");
        prev=Word(Word(vm.Get())+0x22c);
        Word(Word(vm.Get())+0x22c)=P(&sim);
        sim.rules.vt[0x84/4]=P(reinterpret_cast<void*>(Responses));
        sim.rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        sim.data[0x8dc/4]=P(vm.wrapper);
        sim.data[0x8d0/4]=P(terrain);
        sim.data[0x938/4]=P(armies);
        sim.data[0x93c/4]=sim.data[0x940/4]=P(armies+4);
        Call(0xb7f3f0,{P(&sim)+0x58});
        army[0x268/4]=P(&sim);
        for (U offset:{0x100,0x120}) Call(0x402ec0,{0,P(army)+offset});
        for (U i=1;i<=3;++i) {
            U result[3]{};
            Call(0x404650,{0,0,0,0,i,P(result)},{P(army)+(i==1 ? 0x100u:0x120u)});
        }
        inf.Init(P(&sim),P(army));
        brain.At(0x34)=P(army);
        brain.At(0xcc)=P(&sim);
        brain.At(0xd4)=P(strategy);
        strategy[0x4c/4]=P(&brain);
        strategy[0x60/4]=P(raw);
        strategy[0x7c/4]=budget.m;
        for (U r:{0,1}) {
            budget.Add(8,r,1,0);
            budget.Credit(t.Funds(),8,r);
        }
        Word(troop.Obj()+0x19c)=P(bp);
        Word(troop.Obj()+0x1b0)=P(enemy);
        blip[0x75c/4]=P(perArmy);
        blip[0x2cc/4]=troop.Obj()+4;
        U fresh[0xb8/4]{},empty[0x5c/4]{};
        Check(Call(0x934720,{},{P(fresh)})==P(fresh));
        Check(fresh[0]==0x138ab10 && !fresh[4] && fresh[8]==fresh[9] && !fresh[0xac/4]);
        Value(fresh[0x40/4]); Value(fresh[0x44/4]); Value(fresh[0xa0/4]);
        Call(0x934810,{0,0,0,0,0,P(fresh)});
        Check(Call(0x9355c0,{},{P(empty)})==P(empty));
        Check(!empty[3] && !empty[0x2c/4] && !empty[0x34/4] && !empty[0x44/4]);
        // Exercise the isolated map destructor and then put a new empty map
        // back in its place for the task's normal destruction.
        Call(0x935670,{P(empty)+0x24});
        Check(!empty[0x28/4] && !empty[0x2c/4]);
        U head=Call(0x93a630);
        Word(head)=Word(head+4)=Word(head+8)=head;
        reinterpret_cast<unsigned char*>(head)[0x21]=1;
        empty[0x28/4]=head;
        Call(0x935650,{0,P(empty)},{0});
        Call(0x408d00,{P(stage)});
        brain.At(0xec)=P(stage);
        Check(Call(0x9356a0,{},{P(raw),P(&brain)})==P(raw));
        Check(raw[3]!=0 && !raw[5] && raw[6]==P(&brain));
        Value(raw[0x2c/4]);
        Value(raw[0x54/4]);
        Value(Tick());
        raw[0x54/4]=t.Period();
        stats32::Init(keys[0],"wrong"); stats32::Init(keys[1],"key");
        for (U j=0;j<t.Count();++j) {
            auto& e=spec[j];
            e.event=t.Kind(j);
            e.repeat=t.Repeat(j);
            e.strings={0,keys,keys+2,keys+2};
            stats32::Init(e.category,t.HasCategory(j) ? "LAND":"");
            stats32::Init(e.resource,t.Resource(j));
            e.threat=t.Threat(j);
            e.alliance=2;
            e.minimum=t.Minimum(j);
            e.maximum=-1;
        }
        for (U i=0;i<2;++i) {
            auto* entry=response[i];
            entry[1]=P(&sim.rules);
            entry[0x64/4]=6;
            entry[0x6c/4]=t.Maximum(i);
            entry[0x74/4]=P(spec+(i ? t.Split():0));
            entry[0x78/4]=entry[0x7c/4]=P(spec+(i ? t.Count():t.Split()));
        }
        catalog.Add("two",response[1]);
        catalog.Add("one",response[0]);
        catalog.Finish(P(index));
        blueprint32::Run(vm,"brain:AddAllSkirmishEvents()");
        if (t.n%7==3) Call(0x935a00,{},{P(raw),P(response[1])});
    }
    ~Original() {
        Call(0x408db0,{0,0,0,0,P(stage)});
        Check(!raw[3]);
        // The manager drops arrays of pointers. Destroy the separately allocated records too.
        for (U p=raw[0x34/4];p<raw[0x38/4];p+=4) {
            U r=Word(p);
            for (U q=Word(r+0x18);q<Word(r+0x1c);q+=4) {
                U e=Word(q);
                Call(0x934810,{0,0,0,0,0,e});
                Call(0xefe003,{},{e});
            }
            if (Word(r+0x18)) Call(0xbbc8a0,{},{Word(r+0x18)});
            Call(0xefe003,{},{r});
        }
        Call(0x935650,{0,P(raw)},{0});
        brain.At(0xec)=brain.At(0xd4)=0;
        Call(0x408d40,{},{P(stage)});
        for (U j=0;j<trial.Count();++j) {
            stats32::Take(spec[j].category);
            stats32::Take(spec[j].resource);
        }
        for (auto& k:keys) stats32::Take(k);
        inf.Reset();
        for (U offset:{0x100,0x120}) Call(0x402df0,{0,P(army)+offset});
        Word(Word(vm.Get())+0x22c)=prev;
        current=nullptr;
    }
    void Signal(U step) {
        bp[0x5c/4]=trial.Ordinal(step);
        enemy[2]=trial.Army(step);
        perArmy[1]=trial.Flags(step);
        inf.ScoresAt(0,2).observed[0]=trial.Score(step);
        constexpr U base[]={0x936060,0x9360f0,0x936180};
        Call(base[step%3],{P(raw)});
        Call(0x9361e0,{P(raw),P(blip)});
        Call(step%2 ? 0x935e70:0x935d60,{P(raw)},{troop.Obj()});
        if (step%4==1) Call(0x9362f0,{P(raw)},{troop.Obj()});
        if (step%4==0) Call(0x967610,{0,0,0,0,P(strategy)},{0,0x79656b,0,0,0,3,15});
    }
    U Tick() { return Call(0x9358c0,{0,P(raw)}); }
    void Dump() {
        Value(raw[0x50/4]); Value(raw[0x58/4]);
        Value((raw[0x48/4]-raw[0x44/4])/4);
        for (U p=raw[0x44/4];p<raw[0x48/4];p+=4) Value(Word(Word(p)+0x40));
        Value((raw[0x38/4]-raw[0x34/4])/4);
        for (U p=raw[0x34/4];p<raw[0x38/4];p+=4) {
            U r=Word(p);
            Check(Word(r+4)==P(&brain));
            Value(Word(r+0x24)==P(response[0])); Value(Word(r+8)&255); Value(Word(r+0x10));
            Value((Word(r+0x1c)-Word(r+0x18))/4);
            for (U q=Word(r+0x18);q<Word(r+0x1c);q+=4) {
                U e=Word(q);
                Check(Word(e+0xb0)-Word(e+0xac)==4 && Word(Word(e+0xac))==r);
                Value(Word(e+0x40)); Value(Word(e+0x44));
                Value(Word(e+0x10)!=0); Value(Word(e+0x38)); Value(Word(e+8)&255);
            }
        }
        Check(!vm.Top());
    }
};
} // namespace skirmevents

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 1;
    script32::Runtime runtime;
    aibrain32::Setup();
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    for (auto f:{0x106be30,0x1084240,0x1084260,0x1067a50,0x1067c90,0xb661b0}) Call(f);
    Call(0x106d360);
    aibrain32::Describe();
    return skirmevents::Cases<skirmevents::Original>(argc,argv);
}
