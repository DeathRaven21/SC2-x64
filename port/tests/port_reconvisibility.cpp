#include "../src/moho/AiReconDB.h"
#include "../src/moho/EntityIntel.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/UnitBlueprint.h"
#include "reconvisibility_fixture.h"

namespace recon {
using namespace Moho;
struct Rules final : RRuleGameRules {
    EntityCategory values[3];
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    Rules() {
        for (U i=0;i<3;++i)
            for (U k=0;k<8;++k) if (exclusions[i]&(1u<<k)) values[i].mSet.Add(k);
    }
    const EntityCategory& LookupCategory(const char* name) const override {
        std::printf("{%s}",name);
        for (U i=0;i<3;++i) if (!std::strcmp(categories[i],name)) return values[i];
        std::abort();
    }
};
struct Army final : SimArmy {
    Sim* sim=nullptr;
    Sim* GetSim() const override {return sim;}
    CAiBrain* GetBrain() const override {return nullptr;}
    CArmyStats* GetStats() override {return nullptr;}
};
struct Native {
    STIMap map{width,height};
    Sim sim;
    Rules rules;
    Army armies[3];
    std::unique_ptr<CAiReconDBImpl> db[3];
    RUnitBlueprint bp{"test",&rules};
    CIntel intel;
    Unit unit{&sim};
    Entity ordinary{&sim};
    ReconBlip blip{&sim};
    explicit Native(U mode) {
        CAiReconDBImpl blank;
        Check(!blank.Owner() && !blank.mGrids[0] && !VisibleToArmy(ordinary,armies));
        sim.mMap=&map;
        sim.mRules=&rules;
        map.SetPlayableArea({2,1,width-1,height-2});
        unit.mConstant.mBlueprint=&bp;
        unit.mSpatial=std::make_unique<EntitySpatialState>();
        unit.mSpatial->intel=&intel;
        for (U i=0;i<3;++i) {
            auto& a=armies[i];
            a.mConstant.mIndex=i;
            a.sim=&sim;
            sim.mArmies.push_back(&a);
            db[i]=std::make_unique<CAiReconDBImpl>(a,bool((mode>>i)&1));
            a.mRecon=db[i].get();
            Check(db[i]->Owner()==&a && db[i]->mMap==&map && db[i]->mSim==&sim);
            for (U j=0;j<8;++j) {
                const auto& g=db[i]->mGrids[j];
                Check(bool(g)==bool(j>=2 || ((mode>>i)&1)));
                if (g) Show(g->Step());
            }
        }
        std::putchar('\n');
    }
    void Step(const Input& v) {
        for (U i=0;i<3;++i) {
            auto& links=armies[i].mVariable.mSets[ALLIANCE_Ally];
            links.ResetStorage();
            for (U k=0;k<3;++k) if (v.Allied(i,k)) links.Add(k);
            for (U j=0;j<8;++j)
                if (auto& grid=db[i]->mGrids[j]) {
                    for (int z=0;z<grid->Height();++z)
                        for (int x=0;x<grid->Width();++x) grid->Cell(x,z)=v.Value(i,j,z*grid->Width()+x);
                }
        }
        map.SetWater(v.water,2.5f);
        armies[0].mVariable.mUnknown10C=v.full;
        bp.mBlueprintOrdinal=int(v.ordinal);
        for (U j=0;j<3;++j) intel.mFlags[2+j]={v.Sensor(2*j),v.Sensor(2*j+1)};
        gpg::Vector3 point{v.point.x,v.point.y,v.point.z};
        gpg::Rect2i box{v.box.x0,v.box.z0,v.box.x1,v.box.z1};
        auto& r=*db[0];
        Show(r.Visibility(point,v.mask));
        Show(r.Visibility(box,point.y,v.mask));
        Entity* objects[]{nullptr,&unit,&ordinary,&blip};
        for (auto* e:objects) {
            if (e) {
                e->mVariable.mLayer=ELayer(v.layers);
                e->mArmy=v.army==3?nullptr:&armies[v.army];
                e->mVariable.mTransform28.position={v.object.x,v.object.y,v.object.z};
                Show(VisibleToArmy(*e,armies));
            }
            Show(r.VisibilityFor(e,point,v.mask));
            Show(r.VisibilityFor(e,box,point.y,v.mask));
        }
    }
};
} // namespace recon
int main(int argc,char** argv) {return recon::Cases<recon::Native>(argc,argv);}