#include "cmdr_host.h"
#include "spatial_entities.h"
#include "unit_weapon.h"
#include "influence_map.h"
#include "../scout_fixture.h"

namespace scout {
using namespace platoon32;
struct Original : cmdr::Original {
    TrialData t;
    U owner[0x320/4]{},foe[0x320/4]{0x137c9bc,0,1};
    U armies[3]{0,P(foe),P(owner)},bit=2;
    U visibility[21]{},recon=P(visibility);
    std::vector<std::uint16_t> elevation=std::vector<std::uint16_t>(257*257);
    spatial32::Space space{256,256};
    influence32::Map influence;
    U attacker[0xb0/4]{0x1367f84},bp[0x3c0/4]{};
    weaponunit32::Weapon weapon;
    U slot=weapon.Obj();
    U graph[10]{},entry[22]{},sentinel[22]{},head[31]{},node[3][31]{};
    stats32::Text link[2]{};
    struct Intel { U vtable;Sample point; };
    static_assert(sizeof(Intel)==28);
    std::vector<Intel> points;
    Platoon pool;
    static U __thiscall Seen(U obj,U) { return obj; }
    static U __thiscall Parse(void* catalog,category32::Category* out,const char* text) {
        Check(!std::strcmp(text,"MASSEXTRACTION"));
        out->Init();out->helper=P(catalog);out->Add(33);
        return P(out);
    }
    void InitGraph() {
        Word(sim+0x8f4)=P(graph);
        graph[7]=P(sentinel);graph[8]=1;graph[9]=Bits(10);
        sentinel[0]=sentinel[1]=sentinel[2]=P(entry);sentinel[21]=0x101;
        entry[0]=entry[1]=entry[2]=P(sentinel);entry[21]=1;
        stats32::Init(At(P(entry)+12),t.Graph());
        entry[10]=0x1362c90;entry[12]=P(head);entry[13]=3;
        stats32::Init(At(P(entry)+56),t.Graph());
        for (int i=0;i<3;++i) {
            auto* n=node[i];
            n[0]=i==1?P(node[0]):P(head);
            n[1]=i==1?P(head):P(node[1]);
            n[2]=i==1?P(node[2]):P(head);n[30]=1;
            auto name=std::to_string(i);
            stats32::Init(At(P(n)+12),name.c_str());
            U* v=n+10;v[0]=0x1362c70;
            stats32::Init(At(P(v)+4),name.c_str());
            v[8]=Bits(28.f+64.f*i);v[9]=Bits(1);v[10]=Bits(28);
            if (i<2 && !t.Broken()) {
                stats32::Init(link[i],std::to_string(i+1).c_str());
                v[12]=P(link+i);v[13]=v[14]=P(link+i+1);
            }
            v[15]=Bits(1);head[i]=P(n);
        }
        head[30]=0x101;
    }
    explicit Original(TrialData trial) : cmdr::Original(cmdr::Scenario{4}),t(trial) {
        pool.Init(world,"ArmyPool","ai","pattern");
        pool.At(0x34)=sim;pool.Add(0,"None");
        std::memcpy(owner,world.army,sizeof(world.army));
        army=P(owner);brain[0x34/4]=army;
        platoon.At(0x128)=pool.At(0x128)=army;
        platoon.At(0xfc)=P(base);
        Word(actor+0x1b0)=army;
        owner[0x128/4]=P(&bit);owner[0x12c/4]=P(&bit)+4;
        owner[0x270/4]=P(&recon);visibility[19]=P(reinterpret_cast<void*>(Seen));
        heights[0]=P(elevation.data());heights[1]=heights[2]=257;
        map[4]=map[5]=256;map[0x1534/4]=0;
        Word(sim+0x938)=P(armies);Word(sim+0x93c)=Word(sim+0x940)=P(armies+3);
        Word(sim+0x928)=P(&space);
        rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        auto pos=t.Origin();
        std::memcpy(reinterpret_cast<void*>(actor+0xb0),&pos,12);
        Word(actor+0x358)=t.Movement();Word(actor+0x35c)=t.Path();
        Word(actor+0x738)=~0u;
        blueprint32::Run(vm,actorScript);
        scripttask32::Attach(vm,actor+8,"actor");
        if (t.Armed()) {
            Word(actor+0x848)=P(attacker);
            attacker[0x40/4]=actor;
            attacker[0x90/4]=P(&slot);attacker[0x94/4]=P(&slot)+4;
            Call(0x5aa410,{0,0,0,0,P(bp)+0x288});
            Word(P(bp)+0x84)=6;Word(slot+0x48)=P(bp);Word(slot+0x54)=actor;Word(slot+0x7c)=1;
        }

        auto enemy=units[1].Entity();
        Word(enemy+0x1a8)=P(foe);
        Word(enemy+0x184)=0;Word(enemy+0x14c)=1;
        auto v=t.Enemy();
        std::memcpy(reinterpret_cast<void*>(enemy+0xa8),&v,12);
        if (t.Present()) {
            empty.Add(33);
            Point box[]={{v.x-.25f,v.y-.25f,v.z-.25f},{v.x+.25f,v.y+.25f,v.z+.25f}};
            space.Add(enemy,0x100);space.Update(enemy,&v,box);
        }
        influence.Init(sim,army);
        auto cell=Call(0x82cf30,{0,0,0,0,influence.Value()},{P(&v)});
        influence.ScoresAt(cell,1).observed[6]=t.Threat();
        Word(Word(platoon.At(0x38))+0x28)=1;
        for (U i=0;i<t.Count();++i) points.push_back({0x138c100,t.At(i)});
        strategy[0x94/4]=P(points.data());
        strategy[0x98/4]=strategy[0x9c/4]=P(points.data())+points.size()*sizeof(Intel);
        InitGraph();
    }
    ~Original() {
        Check(!Word(units[1].Obj()+4));
        if (t.Present()) space.Remove(units[1].Entity());
        if (t.Armed()) Call(0x5a7c20,{P(bp)+0x288});
        Call(0x4fb400,{},{actor+8});
        influence.Reset();
        army=P(world.army);pool.At(0x128)=platoon.At(0x128)=army;
        brain[0x34/4]=army;Word(actor+0x1b0)=army;
    }
    void Begin() {
        Word(root+0x40)=t.Air()?19:20;
        Check(!Call(0x9009e0,{0,root}));
        task=Word(Word(root+12)+16);
        Check(Word(task)==(t.Air()?0x13858d4u:0x1385920u));
        if (!t.Air()) {
            auto squad=platoon.Get(1);
            Check(Word(squad+0x50)-Word(squad+0x4c)==40);
            Check(Word(task+0x54)==Bits(35) && !Word(task+0x40));
            if (t.Tracking()) Call(0x630860,{task+0x40,0,0,0,units[1].Obj()});
            if (t.Lost()) Word(units[1].Obj()+0x18c)|=256;
        }
        auto p=t.Start();
        std::memcpy(reinterpret_cast<void*>(task+(t.Air()?0x40:0x48)),&p,12);
        if (t.Busy()) Move(p,false,false,6,true);
    }
    void Tick() {
        Value(Call(t.Air()?0x8d4f10:0x8d58d0,{0,task}));
        Show(*reinterpret_cast<Point*>(task+(t.Air()?0x40:0x48)));
        Value(!t.Air() && Word(task+0x40)==units[1].Obj()+4);
        Value(Word(actor+0x888)==pool.Obj());Value(graph[9]);
        std::printf("%s ",At(platoon.Obj()+0xd8).c_str());
        for (auto& rec:points) Value(rec.point.sonar);
        blueprint32::Run(vm,"result=tostring(actor.clears)");
        std::printf("clears=%s ",blueprint32::Result(vm).c_str());
        Check(!vm.Top());
    }
};
} // namespace scout
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    spatial32::Prepare();
    int result=scout::Cases<scout::Original>(argc>1?std::atoi(argv[1]):512);
    porder::Finish();
    return result;
}
