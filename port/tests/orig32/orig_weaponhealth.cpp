#include "blueprint.h"
#include "weapon_world.h"
#include "../weaponhealth_fixture.h"

namespace weaponhealth {
using namespace spawn32;
struct Side {
    U vt,indexOffset=0,index=0,body[0x260/4]{},methods[32]{},brain[56]{},data[11]{},influence[12]{};
    static U __thiscall GetStats(Side* s) { return P(s->data); }
    static U __thiscall GetBrain(Side* s) { return P(s->brain); }
    static U __thiscall GetMap(Side* s) { return P(s->influence); }
    Side() : vt(P(methods)) {
        methods[6]=P(reinterpret_cast<void*>(GetMap));
        methods[7]=P(reinterpret_cast<void*>(GetBrain));
        methods[21]=P(reinterpret_cast<void*>(GetStats));methods[31]=0x80f1d0;
        Check(Call(0x80ae40,{},{P(data),0})==P(data));
        Check(Call(0x82ce90,{},{P(influence)})==P(influence));
    }
    ~Side() {
        Call(0x82d820,{},{P(influence)});
        Call(0x8119a0,{0,0,0,0,P(data)+0x20});Call(0x80af00,{P(data)+0x14});Call(0x80aed0,{0,0,0,0,P(data)});
    }
    void Stats(const char* name) {
        U item=Call(0x64f9a0,{},{P(data),P(name),0});
        Show(item ? Word(item+0x24):0);
    }
};
static U __thiscall Value(U p) { return p+4; }
struct Driver : WeaponWorld {
    Side sides[2];
    unit32::Unit victim;
    U previous,vt[3]{0,0,P(reinterpret_cast<void*>(Value))},var[2]{P(vt)},values[1]{P(var)};
    U armor[12]{},collision[8]{},u=victim.Obj(),e=u+8;
    Driver() {
        previous=Call(0xecd710,{},{vm.Get()});
        Call(0xecd720,{},{vm.Get(),sim});
        Word(0x18ca52c)=sim;Word(0x18dd01c+12)=0;
        Word(sim+0x9fc)=P(values);Word(sim+0xa00)=P(values)+4;
        auto methods=[&](U id,const char* name) {
            U value[5]{};
            Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{id,P(value)});
            blueprint32::Set(vm.Get(),value,name);blueprint32::Release(value);
        };
        methods(0x1577d9c,"projectile_methods");
        methods(0x1577d24,"unit_methods");
        blueprint32::Run(vm,script);
        for (U i=0;i<2;++i) {
            U obj=i?e:owner.Entity();
            Call(0x4fb060,{},{obj});unit32::SetupEntity(obj,true);
            armies[i]=P(sides+i);sides[i].index=i;
            Word(obj+0x1a8)=armies[i];Word(obj+0x190)=11+i;
            Word(obj+0x194)=P(plane);Word(obj+0x1a4)=sim;
            scripttask32::Attach(vm,obj,i?"victim":"source");
        }
        Word(P(plane)+0x690)=2;
        Word(u+0x870)=P(armor);armor[0]=armor[1]=armor[2]=P(armor);armor[11]=0x101;
        Word(e+0x1d8)=0;
        Word(e+0x1d4)=P(collision);Word(e+0x98)=Bits(1);
        space.Add(e,0x100);
        Word(w+0x4c)=bp;
    }
    ~Driver() {
        space.Remove(e);
        for (U obj:{e,owner.Entity()}) Call(0x4fb400,{},{obj});
        Word(0x18ca52c)=0;
        Call(0xecd720,{},{vm.Get(),previous});
    }
    void Step(const Sample& v) {
        Battle q(v);
        Configure(q.settings);
        Vec zero{};
        gpg::Sphere sphere{q.center,.75f};
        gpg::AxisAlignedBox box{q.center-q.delta,q.center+q.delta};
        Call(0x531110,{0,P(&sphere),P(&zero)},{P(collision)});
        std::memcpy(&Word(e+0x24c),&box,sizeof box);
        space.Update(e,&q.center,&box);
        Word(e+0x2b4)=!q.gated;Word(e+0x14c)=q.air?16:1;
        Word(e+0x8c)=Bits(q.health);Word(e+0x90)=Bits(120);
        Word(e+0x184)=Word(u+0x9b0)=0;
        Word(u+0x318)=Word(u+0x31c)=0;Word(u+0x300)=q.protectedUnit;
        Word(u+0x724)=Bits(q.scale);
        for (U offset:{0x98,0xb4,0x1ac}) {
            U at=owner.Entity()+offset;
            Word(at)=Bits(1);std::memcpy(&Word(at+16),&q.launch,12);
        }
        Word(w+0x5c)=2;std::memcpy(&Word(w+0x68),&q.center,12);
        Word(w+0xb0)=Bits(q.amount);
        blueprint32::Run(vm,"ready()");
        Tick();
        Check(Word(head)!=head);
        U shot=Word(head)-0x60,id=Word(shot+0x190);
        Check(Find(id)==shot && Call(0x7895c0,{shot})==owner.Entity() && Word(shot+0x338)==Bits(q.amount));
        Show(id);
        bool pending=false;
        for (U t=0;t<14;++t) {
            Word(sim+0x920)=v.tick+t;
            Call(0x408ec0,{0,stage});
            Show(Word(shot+0x1d0));Show(Word(shot+0x334));Show(Word(shot+0x38c));
            Poses(&Word(shot+0x1bc),3);
            Call(0x75e9d0,{},{shot});
            if (pending) break;
            float interval;
            std::memcpy(&interval,&Word(shot+0x334),4);
            pending=interval>=0;
        }
        Show(Word(e+0x8c));Show((Word(e+0x184)>>8)&255);Show(Word(e+0x60)!=e+0x60);
        sides[0].Stats("DamageStats_TotalDamageDealt");
        sides[1].Stats("DamageStats_TotalDamageReceived");
        sides[1].Stats("Units_Killed");
        std::printf("[%s]",blueprint32::Result(vm).c_str());
        Check(pending);blueprint32::Run(vm,q.Verify());
        Check(Word(e+0x8c)==Bits(q.Remaining()) && bool(Word(e+0x184)&0xff00)==(q.Remaining()==0));
        Call(0x760110,{0,shot});Call(0x76ce40,{},{db});Call(0x408ec0,{0,stage});
        Check(!taskcounts32::Count(0x72b770));
        if (Word(head)!=head) {
            Check(Word(head)==e+0x60 && Word(head+4)==e+0x60);
            Word(e+0x60)=Word(e+0x64)=e+0x60;
            Word(head)=Word(head+4)=head;
        }
        Check(!Find(id) && !vm.Top());
    }
};
} // namespace weaponhealth
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    // Resolve the damage counter before the blueprint fixture specializes type_info::name.
    taskcounts32::Prepare();bvser32::Redirect();
    Check(!taskcounts32::Count(0x72b770));
    projlaunch::PrepareWeapons();
    using namespace spawn32;
    unit32::RegisterUnits(false,true,false);
    Call(0x1079620);Call(0x1066630);
    Call(0x1078400);Call(0x1078410);
    for (U f=0x10797e0;f<0x10799f0;f+=16) Call(f);
    for (U f:{0x107b260,0x107f8b0,0x107f8c0,0x107f8d0,0x107f8e0,0x107f8f0,
              0x107f900,0x107f910,0x107f940,0xb661b0}) Call(f);
    projlaunch::ShowBindings();
    int rc=projlaunch::Cases<weaponhealth::Driver>(argc,argv);
    weaponvm::Finish();
    return rc;
}