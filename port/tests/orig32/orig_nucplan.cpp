#include "cmdr_host.h"
#include "unit_weapon.h"
#include "ai_marker.h"
#include "influence_map.h"
#include "../nuc_plan_fixture.h"

namespace nucPlan {
using namespace platoon32;
struct Driver : cmdr::Original {
    Case test;
    U owner[0x320/4]{},foe[0x320/4]{0x137c9bc,0,1},armies[2]{P(owner),P(foe)},enemies=2;
    U actions[5]{},attacker[0xb0/4]{},table[46]{},bp[0x3c0/4]{},clears=0;
    weaponunit32::Weapon gun;
    U slot=gun.Obj();
    unit32::Unit cargo[21];
    U children[21]{};
    marker32::Utility utility{sim};
    std::uint16_t elevation[129*129]{};
    std::uint8_t region[128*128]{},cost[128*128]{};
    struct Grid { std::uint16_t w=128,h=128;U pad=0,origin=0;const std::uint8_t* data; };
    Grid r{128,128,0,0,region},c{128,128,0,0,cost};
    U rv=P(&r),cv=P(&c),ptrs[16]{},paths[5]{0,P(ptrs),P(ptrs+8),P(ptrs+8),P(ptrs+16)},address=P(paths);
    influence32::Map influence;
    static Driver* Self() { return static_cast<Driver*>(current); }
    static bool __thiscall Eligible(void*,U unit) {
        Check(Self()->actor==unit);
        Value(100);
        return Self()->test.Eligible();
    }
    static void __thiscall ApplyJob(void* me,U unit,U source) {
        Check(Self()->actor==unit && P(Self()->brain)==source && Word(unit+0x884)==P(me));
        Value(200);
    }
    static void __thiscall Desired(void* obj,U target) {
        Check(P(obj)==P(Self()->attacker) && !Word(target));
        ++Self()->clears;
    }
    explicit Driver(Case t) : cmdr::Original({4}),test(t) {
        blueprint32::Run(vm,carrier::init);
        std::memcpy(owner,world.army,sizeof(world.army));
        owner[0x2c4/4]=P(world.list);
        army=P(owner);owner[2]=0;owner[0x308/4]=Bits(100);
        brain[0x34/4]=army;platoon.At(0x128)=army;
        Word(sim+0x8f4)=utility.obj;
        if (t.Marker()) utility.Put(3,5,5,6,"landing");
        heights[0]=P(elevation);heights[1]=heights[2]=129;map[4]=map[5]=128;
        Word(sim+0x92c)=P(&address);
        map[0x1534/4]=map[0x1538/4]=0;
        Word(types[0].Obj()+0x260)=Bits(25.f);
        for (int i=0;i<8;++i) {ptrs[i]=P(&rv);ptrs[i+8]=P(&cv);}
        std::memset(region,1,sizeof region);
        if (t.Blocked()) std::memset(cost,255,sizeof cost);
        for (int i=0;i<129*129;++i) elevation[i]=1+i%247;
        Word(sim+0x938)=P(armies);Word(sim+0x93c)=Word(sim+0x940)=P(armies+2);
        Word(army+0x128)=P(&enemies);Word(army+0x12c)=P(&enemies)+4;
        Word(army+0x1f4)=t.Rush()?30:0;
        Word(army+0x1f8)=Bits(t.Radius());
        influence.Init(sim,army);
        for (int i=0;i<16;++i) {
            auto* scores=influence.ScoresAt(i,1).observed;
            scores[9]=t.Economy(i);scores[6]=t.Defense(i);
        }
        for (int i=0;i<N;++i) {
            Word(units[i].Obj()+0x1b0)=army;
            Word(types[i].Obj()+0x650)=Bits(i?0:t.Cost());
        }
        Point p{8,1,8};std::memcpy(reinterpret_cast<void*>(actor+0xb0),&p,12);
        Word(actor+0x318)=t.Building()?32:0;Word(actor+0x360)=U(t.Disabled())<<24;
        Word(actor+0x880)=t.Base()?P(base):0;Word(actor+0x884)=t.Busy()?P(item):0;
        Word(actor+0x738)=t.Allowed()?~0u:0;
        base[0x38/4]=P(manager);
        actions[2]=P(reinterpret_cast<void*>(Eligible));
        actions[4]=P(reinterpret_cast<void*>(ApplyJob));
        item[0]=P(actions);
        std::memcpy(table,reinterpret_cast<void*>(0x1367f84),sizeof table);
        table[9]=P(reinterpret_cast<void*>(Desired));
        attacker[0]=P(table);attacker[0x40/4]=actor;
        attacker[0x90/4]=P(&slot);attacker[0x94/4]=P(&slot)+4;
        Word(slot+0x44)=sim;Word(slot+0x48)=P(bp);Word(slot+0x50)=P(attacker);Word(slot+0x54)=actor;
        Word(slot+0x7c)=t.AirOnly()?16:1;Word(slot+0x10c)=1;
        Word(slot+0xc4)=Bits(t.Range());Word(slot+0xcc)=Bits(t.Range()*t.Range());
        Word(slot+0xd0)=Bits(16.f);
        Word(P(bp)+0x84)=0;Word(P(bp)+0xc8)=Bits(180);Word(P(bp)+0x128)=t.NoGround();
        Check(!Call(0x79c990,{actor},{0}));
        Word(actor+0x848)=P(attacker);
        Check(Call(0x79c990,{actor},{0})==slot && !Call(0x79c990,{actor},{1}));
        for (int i=0;i<t.Count();++i) {
            auto u=cargo[i].Obj();
            Word(u+0x198)=40+i;Word(u+0x19c)=types[1].Obj();
            Word(u+0x1ac)=sim;Word(u+0x1b0)=army;
            children[i]=u+8;
        }
        Word(actor+0x1e8)=P(children);
        Word(actor+0x1ec)=Word(actor+0x1f0)=P(children+t.Count());
        Word(Word(platoon.At(0x38))+0x28)=1;
        Word(root+0x40)=25;
        Check(!Call(0x9009e0,{0,root}));
        task=Word(Word(root+12)+16);
        Check(Word(task)==0x138781c && Word(task+0x44)==actor+4);
        Check(Word(Word(sim+0x9cc)+0x18)==task+0x50);
        Value(Word(task+0x40));
        Word(task+0x24)=t.InitialPhase();
        Word(actor+0x18c)=t.Dead()?256:0;
    }
    int Step() {
        int result=Call(0x8fc9e0,{0,task});
        Value(result);Value(Word(task+0x24));Value((Word(task+0x5c)-Word(task+0x58))/4);Value(clears);
        Trace();Report();
        return result<0?-1:int(Word(task+0x24));
    }
    void Unload() {
        Call(0x7fafc0,{},{P(queues)});
        Word(actor+0x1ec)=P(children);
        if (test.Capture()) Word(actor+0x18c)=256;
    }
    void Finish() {
        U size=(owner[0x2c4/4]-P(world.list))/4;
        Value(size);
        if (size) {
            U group=world.list[0];
            U assigned=Call(0x842550,{0,group,0,0,1});
            Check(assigned && size==1);
            Value(Word(Word(group+0x100)+0x40));
            Value((Word(assigned+12)-Word(assigned+8))/4);
            for (auto& unit:cargo) Value(Word(unit.Obj()+0x888)==group);
            platoon32::Assign(group+0xa0,"Send");
            Call(0x80f0a0,{0,army},{P("Send")});
            Check(owner[0x2c4/4]==P(world.list));
        }
        U before=Word(task+0x50);
        Close();
        Check(Word(Word(sim+0x9cc)+0x18)==before);
        influence.Reset();
        U count=Word(db+12);
        for (U i=0;i<count;++i) {
            U c=Call(0x7ebdc0,{0,0,0,0,db},{0x80000000u+i});
            Check(c);
            bool queued=false;
            for (auto& q:queues) for (U j=0;j<q.values.Size();++j) if (q.values.At(j)==c) queued=true;
            if (!queued) Call(0x7f3070,{0,c},{1});
        }
    }
};
} // namespace nucPlan

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    Call(0x1083d40);
    porder::Prepare();
    Call(0x107eb90);
    if (Call(0x84a9a0)!=0x1577dcc) return 3;
    Call(0x107ed30);
    int result=nucPlan::Cases<nucPlan::Driver>(argc>1?std::atoi(argv[1]):768);
    porder::Finish();
    Call(0x10b6650);
    return result;
}
