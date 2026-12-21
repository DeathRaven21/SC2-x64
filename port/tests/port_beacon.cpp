#include "beacon_fixture.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/SimSpawn.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
extern "C" {
#include <lua.h>
}

namespace beacon {
using namespace Moho;
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    EntityCategory empty,category;
    bool terminus=false;
    RUnitBlueprint* reply=nullptr;
    const EntityCategory& LookupCategory(const char* name) const override {
        return terminus && !std::strcmp(name,"TELEPORTATIONTERMINUS")?category:empty;
    }
    RUnitBlueprint* FindUnit(const RResId& id) override {
        Check(id.mName=="target");Show(0xf0);return reply;
    }
};
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Capture : SimSpawnService {
    Unit* owner=nullptr;
    Unit* next=nullptr;
    bool created=false;
    VTransform pose{};
    Unit* ConstructUnit(const SUnitCreationData& c) override {
        Check(c.mArmy==owner->mArmy && c.mBlueprint==next->GetUnitBlueprint() &&
              c.mBuilder==owner && !c.mMode && c.mFlag24 && !c.mFlag25 && c.mFlag30 && !created);
        created=true;pose=c.mPose;
        return next;
    }
};
struct Native {
    ScriptState vm;
    lua_State* L=vm.Get();
    Rules rules;
    RUnitBlueprint bp{"carrier",&rules},target{"target",&rules};
    HeightMap heights{16,16};
    STIMap map{heights};
    unsigned char costs[256]{},regions[256]{};
    PathGrid cost{16,16,{},costs},region{16,16,{},regions};
    PathGrids grids;
    Army army;
    Native() {
        CScriptObject::Register(L);Check(!vm.Run(script,"@beacon"));
        rules.category.mSet.Add(0);
        for (U i=0;i<17*17;++i) heights.Data()[i]=std::uint16_t(i*7+15);
        grids.regions.resize(6,&region);grids.costs.resize(6,&cost);
    }
    void Test(const Input& d) {
        std::memset(costs,d.cost,sizeof costs);std::memset(regions,d.region,sizeof regions);
        rules.reply=d.found?&target:nullptr;rules.terminus=d.terminus;
        bp.mAI.mBeaconRange=d.range;bp.mAI.mBeaconName=d.named?"target":"";
        Sim sim;EntityDB db;Capture capture;
        sim.mEntities=&db;sim.mSpawn=&capture;sim.mRules=&rules;sim.mLua=L;
        sim.mPathGrids=&grids;sim.mMap=&map;
        Unit u(&sim),v(&sim),w(&sim),child(&sim);
        capture.owner=&u;capture.next=&w;
        U id=0;
        for (Unit* a:{&u,&v,&w,&child}) {
            a->mConstant.mEntity.value=++id;a->mConstant.mBlueprint=a==&w?&target:&bp;
            a->mArmy=&army;
        }
        for (Unit* a:{&u,&child}) {
            lua_getglobal(L,a==&u?"actor":"passenger");
            Check(a->CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        }
        v.mVariable.mTransform28.position={-4,d.range,9};
        v.mVariable.mUnknown115=d.old==2;v.mUnknown1A1=d.old==3;
        u.mVariable.mTransform28.position={2,0,2};u.mVariable.mUnknown18=0x31|(d.old?4:0);
        auto p=std::make_unique<CAiTransportImpl>(u),q=std::make_unique<CAiTransportImpl>(w);
        u.mTransport=p.get();w.mTransport=q.get();
        if (d.old) p->SetLinkedUnit(&v);
        Show(p->LinkedUnit()==&v);Show(p->BeaconIdle());
        auto before=p->BeaconPosition();
        for (float f:{before.x,before.y,before.z}) Show(Raw(f));
        Show(u.mVariable.mUnknown18);
        if (d.stored) p->mStored.Insert(&child);
        Show(p->Teleport({d.point[0],d.point[1],d.point[2]}));Show(capture.created);
        if (capture.created) {
            U words[7];std::memcpy(words,&capture.pose,sizeof words);
            for (U word:words) Show(word);
        }
        Show(u.mVariable.mUnknown18);Show(p->mLinkedUnit.Get()==&v);Show(p->mLinkedUnit.Get()==&w);
        Show(q->mLinkedUnit.Get()==&u);Show(v.IsDestroyed());
        u.mTransport=nullptr;p.reset();
        Show(u.mVariable.mUnknown18);Show(w.IsDestroyed());Show(child.IsDestroyed());
        q->SetLinkedUnit(nullptr);w.mTransport=nullptr;q.reset();
        Check(db.mEntitySets.Empty());
        Show(U(sim.mDestroyed.size()));
        for (auto* e:sim.mDestroyed) Show(e->mConstant.mEntity.value);
        Check(!lua_gettop(L));lua_getglobal(L,"result");std::puts(lua_tostring(L,-1));
        lua_settop(L,0);Check(!vm.Run("result=''","@reset"));
    }
};
} // namespace beacon
int main(int argc,char** argv) { return beacon::Run<beacon::Native>(argc,argv); }
