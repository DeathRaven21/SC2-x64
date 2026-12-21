#include "skirm_idle_native.h"
#include "skirmjoin_fixture.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/CommandPath.h"

namespace skirmjoin {
using namespace aibrain64;
struct Categories : Catalog {
    EntityCategory extract,structures;
    const EntityCategory& LookupCategory(const char* key) const override {
        Check(!std::strcmp(key,"MASSEXTRACTION"));
        return extract;
    }
    EntityCategory ParseCategory(const char* key) override {
        Check(!std::strcmp(key,"STRUCTURE -FACTORY"));
        return structures;
    }
};

struct Native : skirmidle::Native {
    Categories catalog;
    AiSkirmishBase other;
    AiMarkerUtility markers{&sim};
    CSimResources resources;
    unsigned char cells[4096]{};
    PathGrid grid{64,64,{},cells};
    PathGrids paths;
    std::unique_ptr<RUnitBlueprint> blueprints[Count];

    explicit Native(Trial d) : skirmidle::Native(d,false) {
        sim.mRules=&catalog;
        sim.mGraphs=&markers;sim.mResources=&resources;sim.mPathGrids=&paths;
        paths.regions.push_back(&grid);
        for (auto& p:points) resources.Add(EResourceType(p.type),{p.x,p.z,p.x1,p.z1});
        catalog.extract.mHelper.mRules=catalog.structures.mHelper.mRules=&catalog;
        for (U j=0;j<Count;++j) {
            if (d.Extractor(j)) catalog.extract.mSet.Add(44+j);
            if (d.Structure(j)) catalog.structures.mSet.Add(44+j);
            blueprints[j]=std::make_unique<RUnitBlueprint>(d.Name(j),&catalog);
            auto& b=*blueprints[j];
            b.mBlueprintOrdinal=44+j;
            b.mFootprint.mSizeX=b.mFootprint.mSizeZ=2;
            auto& u=units[j];
            u.mConstant.mBlueprint=&b;
            u.mVariable.mUnknown115=d.State(j)==0;
            u.mUnknown1A1=d.State(j)==1;
            u.mVariable.mTransform28.position={d.X(j),987,d.Z(j)};
        }
        for (auto* b:{&base,&other}) {
            auto& s=*b->mState;
            s.mBrain=&game.self;
            b->mPosition={12,-100,12};
            s.mRadius=b==&base ? d.Radius():20.f;
            s.mEngineerLimit=d.Limit();s.mNeedEngineer=true;
            if (b!=&base || !d.Redirect()) s.mMassPoints=resources.Deposits();
        }
        strategy.mBases["Home"]=&other;
    }
    void Complete(U j) { base.UnitCompleted(units[j]); }
    void Extra(U mode) {
        if (mode) base.AddFactory(units[0]);
        else base.mState->mFactories->Add(units[0]);
    }
    void Counts() {
        for (auto* b:{&base,&other}) {
            auto& s=*b->mState;
            Value(s.mMassBuilt);Value(s.mEngineerCount);Value(s.mNeedEngineer);
            for (auto& unit:units) Value(b->Count(unit));
        }
        auto& s=*base.mState;
        for (auto& unit:units) {
            Value(unit.mSkirmishBase==&base ? 1:unit.mSkirmishBase==&other ? 2:0);
            Value(s.mEngineers->Contains(unit));Value(s.mFactories->Contains(unit));
        }
        Value(s.mEngineers->mCount);
    }
};
} // namespace skirmjoin

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    {
        // A missing snapshot on both matching bases would recurse in x86.
        skirmjoin::Native stale(skirmjoin::Trial{{7}});
        stale.other.mState->mMassPoints.clear();
        stale.Complete(3);
        aibrain64::Check(!stale.units[3].mSkirmishBase && !stale.other.Count(stale.units[3]));
        stale.Finish();
    }
    return skirmjoin::Cases<skirmjoin::Native>(argc,argv);
}
