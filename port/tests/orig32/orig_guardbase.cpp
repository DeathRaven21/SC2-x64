#include "recon_target_host.h"
#include "waypoint_graph.h"
#include "influence_map.h"
#include "../guard_base_fixture.h"

namespace guardBase {
using namespace platoon32;
struct Driver : reconTarget::Original {
    Plan plan;
    Platoon pool;
    U initial[0xc4/4]{},transport[14]{0x1368974},allies=4;
    rulecatalog::Tree bases;
    Graph graph;
    std::uint8_t costs[128*128]{};
    struct Grid { std::uint16_t w=128,h=128;U pad=0,origin=0;const std::uint8_t* values; } grid{128,128,0,0,costs};
    U ref=P(&grid),ptrs[16]{},paths[5]{0,P(ptrs),P(ptrs+8),P(ptrs+8),P(ptrs+16)},address=P(paths);
    void ConfigureExpansion(Plan t) {
        auto start=t.Start(),home=t.Home();
        std::memcpy(reinterpret_cast<void*>(actor+0xb0),&start,12);
        Word(types[0].Obj()+0x260)=Bits(65.f);
        for (auto& value:ptrs) value=P(&ref);
        Word(sim+0x92c)=P(&address);
        Word(actor+0x35c)=0;
        Word(slot+0x10c)=1;Word(slot+0xc4)=Bits(t.Gun());
        Word(army+0x100)=0;Word(army+0x108)=P(&allies);Word(army+0x10c)=P(&allies)+4;
        std::memcpy(initial+0xa0/4,&home,12);
        initial[0x68/4]=1;
        if (t.Initial()) bases.Add("INITIAL",initial);
        if (t.Site()) bases.Add("expansion",base);
        bases.Finish(P(strategy)+0x54);
        graph.Attach(utility,"LandGraph",t.Graph(),start,t.Bend(),t.Center(),0.f);
        Word(types[0].Obj()+0x7f8)=t.Airlift()?1:~0u;
        if (t.Airlift()) {
            U ferry=units[4].Obj();
            transport[13]=2;
            Word(ferry+0x18c)=0;Word(ferry+0x864)=P(transport);
            Word(ferry+0x1b0)=army;
            carriers.Add(36);
            Call(0x8421d0,{},{pool.Obj(),ferry});
        }
    }
    marker32::Utility utility{sim};
    influence32::Map influence;
    U armies[3]{army,P(enemy),army};
    std::uint16_t elevation[129*129]{};
    static U __thiscall Parse(void* rules,Category* out,const char* text) {
        const auto& plan=static_cast<Driver*>(porder::Original::current)->plan;
        std::printf("(%s) ",text);
        out->Init();out->helper=P(rules);
        for (int i=1;i<N;++i) if (plan.Hit(text,i)) out->Add(32+i);
        return P(out);
    }
    explicit Driver(Plan t) : reconTarget::Original(t.Scene()),plan(t) {
        rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        for (int i=1;i<N;++i) empty.Add(32+i);
        Word(army+0x120)=0;bits=2;enemy[2]=1;
        heights[0]=P(elevation);heights[1]=heights[2]=129;map[4]=map[5]=128;
        Word(sim+0x938)=P(armies);Word(sim+0x93c)=Word(sim+0x940)=P(armies+3);
        influence.Init(sim,army);
        influence.ScoresAt(0,1).observed[6]=t.Threat();
        Word(sim+0x8f4)=utility.obj;
        Point v=t.Rally();
        if (t.Marker()) utility.Put(3,v.x,v.y,v.z,"rally");
        base[0x68/4]=t.Active();base[0xac/4]=Bits(t.Radius());
        Point pos=t.Center();
        std::memcpy(base+0xa0/4,&pos,12);
        platoon.At(0xfc)=t.Bound()?P(base):0;
        platoon.At(0x12c)|=1u<<24;
        Word(actor+0x738)=~0u;
        pool.Init(world,"ArmyPool","AI","pattern");
        pool.At(0x34)=sim;pool.At(0x128)=army;
        if (t.Pool()) Check(Call(0x8424a0,{0,0,0,0,pool.Obj()},{0,P("None")}));
        if (t.expansion) ConfigureExpansion(t);
        blueprint32::Run(vm,"actor={}");
        scripttask32::Attach(vm,actor+8,"actor");
        Word(root+0x40)=t.Type();
        Check(!Call(0x9009e0,{0,root}));
        task=Word(Word(root+12)+16);
        if (t.expansion) {
            Check(Word(task)==0x1385cec);
            Value(Word(task+0x40)==P(base));Value(Word(task+0x44));
            if (Word(task+0x40) && t.Phase()) Word(task+0x24)=3;
        } else {
            Check(Word(task)==(t.Type()==26?0x1385c80:t.Type()==27?0x1384e78:0x1385dbc));
            Word(task+0x24)=t.Phase();
        }
        Value(platoon.At(0x12c)>>24);
    }
    int Step(int j) {
        if (plan.expansion) {
            auto p=plan.Center();
            if (j==plan.Arrival()) std::memcpy(reinterpret_cast<void*>(actor+0xb0),&p,12);
            if (j==5) {
                auto* scores=influence.ScoresAt(int(p.x)/32,2).observed;
                scores[7]=plan.Air();scores[8]=plan.Surface();
            }
        }
        U target=task+(plan.expansion?0x4c:0x40);
        if (auto w=Word(target);w && j==(plan.expansion?4:2)) {
            U u=w-4;
            if (plan.Change()==1) Word(u+0x18c)|=1<<8;
            if (plan.Change()==2) Word(u+0xb0)=Bits(plan.Scene().Position(Word(u+0x198)-1).x+150.f);
            if (plan.Change()==3) Word(u+0xb4)=Bits(plan.Scene().Position(Word(u+0x198)-1).y+150.f);
        }
        int result=Call(plan.expansion?0x8e0d20:plan.Type()==26?0x8dfec0:plan.Type()==27?0x8c5d20:0x8e3420,{0,task});
        Value(result);Value(Word(target+8));
        U w=Word(target);
        Value(w?Word(w-4+0x198):0);
        if (plan.expansion) {
            Value(Word(task+0x24));Value(Word(task+0x48)&255);
            auto top=Word(Word(task+12)+16);
            Value(top!=task);
            if (top!=task) {
                for (U at:{0x40,0x58}) for (int i=0;i<3;++i) Value(Word(top+at+4*i));
                result=-1;
            }
        }
        Value(Word(actor+0x888)==pool.Obj());
        Report();
        return result;
    }
    void Finish() {
        Close();
        Call(0x4fb400,{},{actor+8});
        influence.Reset();
        // Superseded orders remain in the command database until their cleanup beat.
        auto count=Word(db+12);
        for (U i=0;i<count;++i) {
            U cmd=Call(0x7ebdc0,{0,0,0,0,db},{0x80000000u+i});
            Check(cmd);
            bool present=false;
            for (auto& q:queues) for (U j=0;j<q.values.Size();++j)
                if (q.values.At(j)==cmd) present=true;
            if (!present) Call(0x7f3070,{0,cmd},{1});
        }
    }
};
} // namespace guardBase

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    Call(0x1083d40);
    porder::Prepare();
    spatial32::Prepare();
    int result=guardBase::Cases<guardBase::Driver>(argc>1?std::atoi(argv[1]):540);
    porder::Finish();
    Call(0x10b6650);
    return result;
}
