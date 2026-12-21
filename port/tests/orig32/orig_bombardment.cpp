#include "recon_target_host.h"
#include "influence_map.h"
#include "../bombardment_fixture.h"

namespace bombardment {
using namespace platoon32;
struct Driver : reconTarget::Original {
    Case plan;
    influence32::Map influence;
    U armies[3]{army,P(enemy),army};
    std::uint16_t elevation[129*129]{};
    explicit Driver(Case t) : reconTarget::Original(t.Scene()),plan(t) {
        Word(army+0x120)=0;bits=2;enemy[2]=1;
        heights[0]=P(elevation);heights[1]=heights[2]=129;map[4]=map[5]=128;
        map[0x1534/4]=t.Water();map[0x1538/4]=Bits(4.5f);
        for (int i=0;i<129*129;++i) elevation[i]=t.Height(i);
        Word(sim+0x938)=P(armies);Word(sim+0x93c)=Word(sim+0x940)=P(armies+3);
        influence.Init(sim,army);
        for (int i=1;i<N;++i) {
            Word(types[i].Obj()+0x404)=U(t.Economy(i));
            auto p=t.Position(i);
            std::memcpy(reinterpret_cast<void*>(units[i].Obj()+0xb0),&p,12);
            *reinterpret_cast<unsigned char*>(units[i].Obj()+0x9af)=t.Disabled(i);
        }
        auto start=t.Origin();
        std::memcpy(reinterpret_cast<void*>(actor+0xb0),&start,12);
        Word(actor+0x738)=t.Allowed()?~0u:0;
        if (t.ArtillerySquad()) Word(Word(platoon.At(0x38))+0x28)=2;
        Word(types[0].Obj()+0x260)=Bits(t.Radius());
        Word(slot+0x10c)=0;
        blueprint32::Run(vm,"actor={}");
        scripttask32::Attach(vm,actor+8,"actor");
        Word(root+0x40)=t.Type();
        Check(!Call(0x9009e0,{0,root}));
        task=Word(Word(root+12)+16);
        Check(Word(task)==(t.Tactical()?0x138583c:0x13857f0));
        Value(Word(task+0x4c));
    }
    void Step(int j) {
        brain[0x38/4]=plan.Enemy(j)?P(enemy):0;
        auto point=plan.Expansion(j);
        std::memcpy(strategy+0xb8/4,&point,12);
        for (int i=0;i<16;++i) influence.ScoresAt(i,1).observed[9]=plan.Score(i,j);
        auto p=plan.Position(j+1),origin=plan.Origin();
        auto u=Call(0x965590,{P(strategy)},{P(&p),Bits(32.f),P(&origin),Bits(plan.Radius())});
        Value(u?Word(u+0x198):0);
        Value(Call(plan.Tactical()?0x8d43b0:0x8d3ed0,{0,task}));
        for (U off:{0x40,0x44,0x48}) Value(Word(task+off));
        Report();
    }
    void Finish() {
        Close();
        Call(0x4fb400,{},{actor+8});
        influence.Reset();
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,sim+0x58,P(digest)});
        for (auto v:digest) Value(v);
        // Earlier attack commands remain in the database after their queues clear.
        auto count=Word(db+12);
        for (U i=0;i<count;++i) {
            U cmd=Call(0x7ebdc0,{0,0,0,0,db},{0x80000000u+i});
            Check(cmd);
            bool queued=false;
            for (auto& q:queues) for (U j=0;j<q.values.Size();++j)
                if (q.values.At(j)==cmd) queued=true;
            if (!queued) Call(0x7f3070,{0,cmd},{1});
        }
    }
};
} // namespace bombardment

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    spatial32::Prepare();
    int result=bombardment::Cases<bombardment::Driver>(argc>1?std::atoi(argv[1]):768);
    porder::Finish();
    return result;
}
