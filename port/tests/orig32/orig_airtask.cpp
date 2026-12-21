#include "attack_path_host.h"
#include "../air_task_fixture.h"

namespace airTask {
using namespace platoon32;
struct Driver : attackPath::Original {
    Plan plan;
    Platoon peer;
    U navigation[0x48/4]{},group[0x5c/4]{},groupPointer=P(group);
    U techHead[17]{},tech[17]{};
    U peerRoot[0x44/4]{},index=2;
    struct List { U* table=nullptr; U pad[7]{}; } list;
    static U __thiscall Parse(void* catalog,Category* out,const char*) {
        out->Init();
        out->helper=P(catalog);
        return P(out);
    }
    explicit Driver(Plan t) : attackPath::Original(t.Scene()),plan(t) {
        armies[0]=army;
        Word(Word(platoon.At(0x38))+0x28)=1;
        Word(actor+0x738)=~0u;
        Word(actor+0x318)=plan.Teleporting()?1<<20:0;
        visibility[7]=0x67e500;
        list.table=visibility;
        owner[0x270/4]=P(&list);
        rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        if (t.surface) {
            Word(actor+0x768)=P(navigation);
            if (t.Grouped()) navigation[0x44/4]=P(&groupPointer);
            Word(actor+0x154)=t.Naval()?8:1;
            if (t.Naval() && t.Teleporting()) Word(actor+0x318)=0;
            if (t.Transit()) {
                std::memset(grids.cost,0,sizeof(grids.cost));
                grids.region[101*128+110]=2;
                if (t.Path()%4==1) grids.cost[101*128+110]=255;
                for (int i=0;i<16;++i)
                    for (int k=0;k<10;++k) influence.ScoresAt(i,1).observed[k]=0;
                Point gate{125,4,11};
                std::memcpy(reinterpret_cast<void*>(units[4].Obj()+0xb0),&gate,12);
                Word(types[4].Obj()+0x24c)=Bits(200.f);
                if (t.Gate()) empty.Add(36);
            }
            owner[0x284/4]=P(techHead);owner[0x288/4]=t.HasTech();
            techHead[0]=techHead[1]=techHead[2]=t.HasTech()?P(tech):P(techHead);
            techHead[16]=0x101;
            if (t.HasTech()) {
                tech[0]=tech[1]=tech[2]=P(techHead);
                tech[3]=13;tech[5]=t.TechReady()?2:0;tech[16]=1;
                stats32::Init(At(P(tech)+0x24),"USP_NAVALTRANSPORT");
            }
            if (t.Blink() && t.Scene().Graph()) {
                Point bend{125,0,2};
                std::memcpy(graph.node[1]+18,&bend,12);
            }
        }
        blueprint32::Run(vm,script);
        scripttask32::Attach(vm,actor+8,"actor");
    }
    void Configure() {
        if (plan.Join()) {
            peer.Init(world,"peer","AI","pattern");
            peer.At(0x34)=sim;peer.At(0x128)=army;
            peer.At(0x100)=P(peerRoot);
            peerRoot[0x40/4]=plan.Type();
            peer.At(0x12c)|=1u<<24;
            team[1]=P(&index);team[2]=team[3]=P(&index)+4;
            strategy[0xac/4]=3;
            owner[0x2c4/4]=world.army[0x2c4/4];
        }
        if (plan.Carrier()) {
            Word(task+0xb4+2*plan.Shift())=Bits(3.f);
            empty.Add(32);
        }
        if (plan.Blink()) platoon.At(0xfc)=P(base);
        for (int j=0;j<plan.Size();++j) {
            U u=units[j].Obj(),type=types[j].Obj();
            Word(u+0x1b0)=army;Word(u+0x18c)=0;
            std::memcpy(reinterpret_cast<void*>(u+0xb0),&attackPath::start,12);
            Word(u+0x768)=P(navigation);Word(u+0x358)=2;Word(u+0x35c)=5;
            Word(u+0x30c)=Word(u+0x308)=3060;
            if (plan.surface) Word(u+0x154)=plan.Naval()?8:1;
            Word(u+0x72c)=Bits(plan.Distance(j));
            Word(type+0x658)=Bits(plan.Cooldown());
            Word(u+0x738)=plan.Caps(j);
            Word(u+0x730)=Bits(plan.Distance(j));
            Word(type+0x660)=Bits(plan.Energy());
            Word(type+0x664)=Bits(plan.Cooldown());
            Word(type+0x7f4)=Bits(plan.Duration(j));
            if (j) Call(0x8421d0,{0,0,0,0,0,1},{plan.Join()?peer.Obj():platoon.Obj(),u});
        }
    }
    void Begin() {
        Word(root+0x40)=plan.Type();
        Check(!Call(0x9009e0,{0,root}));
        task=Word(Word(root+12)+16);
        Check(Word(task)==(plan.Naval()?0x13877bcu:plan.Land()?0x138711cu:0x13868a0u));
        if (plan.Land()) *reinterpret_cast<unsigned char*>(task+0x74)=0;
        auto v=plan.Goal();
        std::memcpy(reinterpret_cast<void*>(task+0x44),&v,12);
        std::memset(reinterpret_cast<void*>(task+0x68),0,12);
        Word(task+0x24)=plan.Phase();
        *reinterpret_cast<unsigned char*>(task+0x94+plan.Shift())=plan.Moving();
        Word(task+0xac+plan.Shift())=Bits(plan.Merge()?7.5f:0.f);
        Word(task+0xa8+plan.Shift())=Bits(plan.Elapsed());
        if (plan.Transit()) {
            Point first{115,2,11};
            for (auto point:{P(&first),task+0x44}) Call(0x691600,{task+0x84+U(plan.Shift())},{point});
        }
        if (plan.Control()) Configure();
        if (plan.WithoutStrategy()) brain[0xd4/4]=0;
        if (plan.ChildDone()) Word(task+0x3c)=2;
        if (plan.surface) Value(plan.Type());
        else std::printf("%s ",At(task+0xc4).c_str());
    }
    int Phase() { return Word(task+0x24); }
    void Step(int step) {
        auto v=plan.At(step,*reinterpret_cast<Point*>(task+0x44));
        std::memcpy(reinterpret_cast<void*>(actor+0xb0),&v,12);
        Value(Call(plan.Naval()?0x8f8490:plan.Land()?0x8efd00:0x8e7570,{0,task}));
        if (plan.Transit()) {
            U thread=Word(task+12),top=Word(thread+16);
            if (top!=task) {
                Check(Word(top)==0x1387c28 || Word(top)==0x1387bdc);
                bool gate=Word(top)==0x1387c28;
                Value(gate?1:2);
                for (U off=0x40;off<0x4c;off+=4) Value(Word(top+off));
                if (gate) Word(units[4].Obj()+0x18c)|=256;
                Check(Call(0x4087a0,{thread})&255);
            } else Value(0);
        }
        if (plan.Control()) {
            auto top=Word(Word(task+12)+16);
            Value(top!=task && Word(top+0x40)==actor+4);
            U squad=platoon.Get(1);
            Value((Word(squad+12)-Word(squad+8))/4);
            auto count=(owner[0x2c4/4]-owner[0x2c0/4])/4;
            Value(count);
            for (int j=0;j<plan.Size();++j) Value(Word(units[j].Obj()+0x888)==platoon.Obj());
            if (count>1) Value(Word(Word(world.list[count-1]+0x100)+0x40));
        }
        Value(Phase());
        for (U j=0x94;j<0x97;++j) Value(*reinterpret_cast<std::uint8_t*>(task+j+plan.Shift()));
        Value(Word(task+0x3c));Value(platoon.At(0x12c)>>24);
        U shift=plan.Shift();
        Value(Word(task+0xa8+shift));Value(Word(task+0xac+shift));Value(Word(task+0xb4+2*shift));
        if (plan.surface) {
            Value(plan.Land()?Word(task+0xb4):0);
            Value(plan.Land()?Word(task+0x74)&255:0);
            Value((group[2]>>8)&255);
        }
        for (U j:{0x5c,0x60,0x64,0x44,0x48,0x4c}) Value(Word(task+j));
        U first=Word(task+0x88+shift),last=Word(task+0x8c+shift);
        Value((last-first)/12);
        for (U i=first;i<last;i+=4) Value(Word(i));
        std::printf("[%s] ",At(platoon.Obj()+0x134).c_str());
        Report();
    }
    void Finish() {
        if (plan.Blink() && owner[0x2c4/4]>owner[0x2c0/4]+4) {
            Call(0x840fb0,{0,world.list[1]},{1});
            owner[0x2c4/4]-=4;
        }
        if (plan.HasTech()) stats32::Take(At(P(tech)+0x24));
        peer.At(0x100)=0;
        Close();
        Call(0x4fb400,{},{actor+8});
    }
};
} // namespace airTask

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    spatial32::Prepare();
    int result=airTask::Cases<airTask::Driver>(argc>1?std::atoi(argv[1]):688);
    if (!result) result=airTask::Cases<airTask::Driver>(argc>1?std::atoi(argv[1]):688,true);
    porder::Finish();
    return result;
}
