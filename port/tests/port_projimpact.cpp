#include "../src/moho/ArmyStats.h"
#include "../src/moho/Projectile.h"
#include "../src/moho/ProjectileImpact.h"
#include "../src/moho/Prop.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "projimpact_fixture.h"
extern "C" {
#include <lua.h>
}

namespace projimpact {
using namespace Moho;
struct Army final : SimArmy {
    CArmyStats stats;
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return &stats; }
    void Value(const char* key) {
        auto* item=stats.GetItem(key,false);
        Show(item?U(item->mValue.load()):0);
    }
};
struct Listener final : ManyToOneListener<EProjectileImpactEvent> {
    U value=3;
    void OnEvent(EProjectileImpactEvent event) override { value=U(event); }
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Army army;
    Listener listener;
    Sim sim;
    STIMap map{32,32};
    Unit unit;
    Prop prop;
    Entity other,launcher,wanted;
    Projectile shot,projectile;
    Entity* objects[5]{&shot,&unit,&projectile,&prop,&other};
    Native() {
        sim.mMap=&map;
        sim.mLua=L;
        CScriptObject::Register(L);
        lua_settop(L,0);
        if (vm.Run(setup,"@projimpact")) std::abort();
        for (U i=0;i<5;++i) {
            lua_getglobal(L,names[i]);
            if (!objects[i]->CScriptObject::Attach(LuaObject(L,-1))) std::abort();
            lua_settop(L,0);
        }
        launcher.mStatsName="LongLabelForUnit";
        launcher.mArmy=&army;
        shot.Set(&listener);
    }
    void Step(const Sample& s) {
        Entity* e=s.which ? objects[s.which]:nullptr;
        Entity* t=s.relation==0 ? nullptr:s.relation==1 ? e:&wanted;
        if (e) {
            e->mConstant.mEntity={(s.flags&1)?0x40000001u:3u};
            e->mVariable.mLayer=ELayer(s.layer);
            e->mParent.Set(s.relation==2?t:nullptr);
        }
        map.SetWater(s.flags&2,3);
        Show(ClassifyImpact(sim,{0,s.y,0},e));
        std::printf(" %s",ImpactName(s.kind));
        listener.value=3;
        launcher.mTrackWeaponStats=s.flags&4;
        shot.mLauncher.Set(s.flags&8?&launcher:nullptr);
        shot.mImpactTime=.5f;shot.mImpactPosition.y=2;
        shot.mImpactEntity.Set(e);
        shot.mImpactKind=s.kind;
        shot.mTarget.mType=s.target;shot.mTarget.mEntity.Set(t);
        Show(DirectHit(shot.mTarget,s.kind,e));
        if (vm.Run(s.script.c_str(),"@input")) std::abort();
        shot.Impact();
        lua_getglobal(L,"result");std::printf(" [%s]",lua_tostring(L,-1));lua_pop(L,1);
        if (lua_gettop(L)) std::abort();
        Show(listener.value);
        Show(Bits(shot.mImpactTime));Show(shot.mImpactKind);
        Show(shot.mImpactEntity.Get()!=nullptr);Show(Bits(shot.mImpactPosition.y));
        army.Value(hitKey);army.Value(missKey);
    }
};
} // namespace projimpact
int main(int argc,char** argv) { return projimpact::Cases<projimpact::Native>(argc,argv); }
