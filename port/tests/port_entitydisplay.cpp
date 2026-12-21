#include "entitydisplay_fixture.h"
#include "../src/moho/EntityDisplay.h"
#include "../src/moho/MeshBlueprint.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/Shield.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitLifecycle.h"

namespace entitydisplay {
using namespace Moho;
struct Native {
    struct Army : SimArmy {
        Sim* GetSim() const override { return nullptr; }
        CAiBrain* GetBrain() const override { return nullptr; }
        CArmyStats* GetStats() override { return nullptr; }
    } army,viewer;
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    RUnitBlueprint bp{"unit",&spec};
    RMeshBlueprint mesh{"visual",&spec};
    Sim sim;
    Entity base{&sim};
    ReconBlip blip{&sim},others[2];
    Unit unit{&sim};
    Shield shield{sim};
    Entity* entities[4]{&base,&unit,&blip,&shield};
    Native(Sample q) {
        army.mConstant.mIndex=0;viewer.mConstant.mIndex=1;
        sim.mArmies={&army,&viewer};
        sim.mFocusArmy=q.focus;sim.mPreviousFocusArmy=q.previous;
        army.mVariable.mSets[q.alliance].Add(1);
        for (auto* e:entities) e->mArmy=&army;
        if (q.Flag(4)) base.mArmy=nullptr;
        bp.mGeneral.mEnvironmental=q.Flag(0);
        unit.mConstant.mBlueprint=&bp;
        auto& refs=unit.EnsureLifecycle().mReconBlips;
        ReconBlip* source[]{&blip,&others[0],&others[1]};
        refs.InsertRange(refs.end(),source,source+q.Blips());
        blip.mPerArmy.resize(2);
        blip.mPerArmy[0].mVisible=q.Flag(1);blip.mPerArmy[1].mVisible=q.Flag(2);
        shield.mOwner.Set(q.Flag(3)?static_cast<Entity*>(&unit):&base);
        base.mVariable.mUnknown110=99;
        base.mVariable.mMesh=q.Flag(5)?&mesh:nullptr;
        mesh.mLODs.resize(q.Lods());
        for (U i=0;i<q.Lods();++i) {
            auto& sets=mesh.mLODs[i].mMaterialSets;
            sets.resize(i?5:q.Sets());
            for (U j=0;j<sets.size();++j) sets[j].mName=names[j];
        }
    }
    void Set(U kind,U field,U mode) {
        auto& e=*entities[kind];
        static const auto apply=std::array{SetOwnerVisibility,SetEnemyVisibility,SetAllyVisibility,SetNeutralVisibility};
        apply[field](e,EVisibilityMode(mode));
        Show(e.mVariable.mVisibility,e.mVariable.mUnknown118,!e.mDirty.Empty());
        Check(sim.mDirty.mNext==&base.mDirty && sim.mDirty.mPrev==&e.mDirty);
    }
    void Texture(const char* key) {
        auto ok=SetEntityTextureSet(base,key);
        std::printf(" %u:%u",U(ok),U(base.mVariable.mUnknown110));
    }
};
} // namespace entitydisplay
int main(int argc,char** argv) { return entitydisplay::Cases<entitydisplay::Native>(argc,argv); }
