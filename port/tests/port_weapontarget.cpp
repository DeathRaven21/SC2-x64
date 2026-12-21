#include "../src/moho/CommandPath.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitWeapon.h"
#include "../src/moho/WeaponBlueprint.h"
#include "weapontarget_fixture.h"

namespace weapontarget {
using namespace Moho;
struct Rules final : RRuleGameRules {
    EntityCategory structures;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    const EntityCategory& LookupCategory(const char* name) const override {
        ValidateName(name);
        return structures;
    }
};
struct Native {
    Rules rules;
    HeightMap heights{size,size};
    STIMap map{heights};
    B regions[size*size]{},costs[size*size]{};
    PathGrid region{size,size,{},regions},cost{size,size,{},costs};
    PathGrids grids;
    Sim sim;
    RUnitBlueprint body{"victim",&rules};
    RWeaponBlueprint bp{"test",&rules};
    Unit shooter{&sim},victim{&sim};
    Entity entity{&sim};
    ReconBlip blip{&sim};
    UnitWeapon w;
    gpg::Vector3 point{};
    Native() {
        std::fill_n(heights.Data(),(size+1)*(size+1),512);
        grids.regions.assign(layers,&region);
        grids.costs.assign(layers,&cost);
        sim.mMap=&map;
        sim.mRules=&rules;
        sim.mPathGrids=&grids;
        w.mUnit=&shooter;w.mSim=&sim;w.mBlueprint=&bp;
    }
    void Prepare(const Sample& d) {
        std::fill_n(regions,size*size,d.region);
        std::fill_n(costs,size*size,d.cost);
        map.SetWater(d.wet,d.level);
        body.mBlueprintOrdinal=d.ordinal;
        point={d.x,d.y,d.z};
        for (Entity* e:{&entity,static_cast<Entity*>(&blip),static_cast<Entity*>(&victim)}) {
            e->mVariable.mTransform28.position=point;
            e->mVariable.mLayer=ELayer(d.layer);
            e->mConstant.mBlueprint=d.missing ? nullptr : &body;
        }
        w.mEnabled=d.active;
        w.mFlags7C=d.flags;
        bp.mAboveWaterTargetsOnly=d.above;
        bp.mBelowWaterTargetsOnly=d.below;
        bp.mCannotAttackGround=d.noGround;
        bp.mIgnoreIfDisabled=d.ignore;
        bp.mTargetPathType=EPathMoveType(d.path);
        if (d.structure) rules.structures.mSet.Add(d.ordinal);
        if (d.deny<2) w.mTargetRestrictDisallow.mSet.Add(d.ordinal+d.deny);
        if (d.only<2) w.mTargetRestrictOnlyAllow.mSet.Add(d.ordinal+d.only);
        auto& m=bp.mTargetRestrictByLayer.mLayers;
        if (d.rule<3) m[LAYER_All].mSet.Add(d.ordinal);
        if (d.rule==1 || d.rule==3) m[ELayer(d.layer)].mSet.Add(d.ordinal+1);
        if (d.rule==2) m[ELayer(d.layer)].mSet.Add(d.ordinal);
    }
    void Test(int kind) {
        blip.mSource.Set(kind==4 ? &victim : nullptr);
        Entity* objects[]={nullptr,&entity,&victim,&blip,&blip};
        auto* e=objects[kind];
        Note(w.CanTarget(e));
        CAiTarget t;
        t.mPosition=point;t.mEntity.Set(e);
        for (int n:{0,1,2,3,-1}) { t.mType=n;Note(w.CanTarget(t)); }
    }
    void End() {
        rules.structures={};
        w.mTargetRestrictDisallow={};w.mTargetRestrictOnlyAllow={};
        bp.mTargetRestrictByLayer.mLayers.clear();
    }
};
} // namespace weapontarget
int main(int argc,char** argv) { return weapontarget::Cases<weapontarget::Native>(argc,argv); }
