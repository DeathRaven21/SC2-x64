#include "ai_brain_lua.h"
#include "skirmdeposits_fixture.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include <windows.h>

namespace skirmdeposits {
using namespace aibrain64;
struct CatalogData : Catalog {
    EntityCategory extract;
    CatalogData() {
        extract.mHelper.mRules=this;
        extract.mSet.Add(33);
    }
    const EntityCategory& LookupCategory(const char* key) const override {
        Check(!std::strcmp(key,"MASSEXTRACTION"));
        return extract;
    }
};
struct TestArmy : SimArmy {
    Sim* GetSim() const override { std::abort(); }
    CAiBrain* GetBrain() const override { std::abort(); }
    CArmyStats* GetStats() override { std::abort(); }
};
struct Base : AiSkirmishBase {
    void UnitIdle(Unit&) override { std::abort(); }
};
gpg::Vector3 V(Point p) { return {p.x,p.y,p.z}; }
struct Native {
    CatalogData rules;
    Sim sim;
    EntityDB db;
    TestArmy armies[4];
    CAiBrain brain;
    RAiSkirmishArchetypeBlueprint plan{"plan",&rules};
    AiSkirmishStrategicManager strategy{brain,sim,plan};
    AiMarkerUtility utility{&sim};
    CSimResources resources;
    SpatialDB spatial{64,64};
    STIMap terrain{64,64};
    gpg::BitArray2D mask{64,64};
    BuildOccupancy space{terrain,mask,mask,&spatial};
    unsigned char cells[4096]{};
    PathGrid grid{64,64,{},cells};
    PathGrids paths;
    Base base,initial;
    Unit units[N];
    std::unique_ptr<RUnitBlueprint> bp[N];
    std::unique_ptr<SpatialEntry> entries[N];
    explicit Native(Trial d) {
        sim.mEntities=&db;sim.mOccupancy=&space;sim.mGraphs=&utility;
        sim.mRules=&rules;sim.mResources=&resources;sim.mPathGrids=&paths;
        brain.mArmy=armies;brain.mSim=&sim;brain.mCommandSpending=&strategy;
        paths.regions.push_back(d.HasGrid() ? &grid:nullptr);
        for (U j=0;j<4;++j) armies[j].mConstant.mIndex=j==3 ? 0:j;
        armies[0].mVariable.mSets[ALLIANCE_Ally].Add(1);
        base.mPosition=V(d.Position());
        base.mState->mBrain=&brain;
        base.mState->mRadius=d.Radius();
        initial.mPosition=V(d.Initial());
        initial.mState->mRadius=d.InitialRadius();
        if (d.HasInitial()) strategy.mBases["INITIAL"]=&initial;
        for (auto& p:Deposits) resources.Add(EResourceType(p.type),{p.x,p.z,p.x1,p.z1});
    }
    ~Native() { brain.mCommandSpending=nullptr; }
    void Marker(U k,Point p) { utility.Add(EMarkerType(k),V(p),"spot"); }
    void Add(U j,Point p,U army,bool dead,bool match) {
        auto& u=units[j];
        bp[j]=std::make_unique<RUnitBlueprint>(std::string(1,char('a'+j)),&rules);
        bp[j]->mBlueprintOrdinal=match ? 33:34;
        u.mConstant.mBlueprint=bp[j].get();
        u.mConstant.mEntity.value=100+j;
        u.mArmy=armies+army;
        u.mVariable.mUnknown115=dead;
        u.mVariable.mTransform28.position=V(p);
        entries[j]=std::make_unique<SpatialEntry>(spatial,j==9 ? 0x200:0x100,&u);
        entries[j]->Update({{p.x-1,p.y-1,p.z-1},{p.x+1,p.y+1,p.z+1}});
    }
    void Scan() { base.ScanMassPoints(); }
    void Refresh() { base.RefreshMassPoints(); }
    void Change() {
        for (U j=0;j<N;++j) units[j].mArmy=armies+j%2;
    }
    void Dump() {
        auto& s=*base.mState;
        Value(s.mMassBuilt);Value(s.mMassAllied);
        for (auto& d:s.mMassPoints) {
            Value(d.area.x0);Value(d.area.y0);Value(d.area.x1);Value(d.area.y1);Value(d.type);
        }
        std::puts("");
        for (auto& u:units) {
            Value(u.mSkirmishBase==&base);
            Value(base.Count(u));
        }
    }
};
} // namespace skirmdeposits

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    for (auto* name:{"a","an extractor blueprint with a long name"}) {
        std::string text=name;
        text.clear();
        aibrain64::Check(text.empty() && !text.c_str()[0]);
    }
    return skirmdeposits::Cases<skirmdeposits::Native>(argc,argv);
}
