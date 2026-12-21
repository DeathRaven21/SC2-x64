#include "recon_target_host.h"
#include "bombardment_fixture.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/PlatoonBombardment.h"

namespace bombardment {
using namespace aibrain64;
using cmdr::Vec;
struct Driver : reconTarget::Native {
    Case plan;
    HeightMap elevation{128,128};
    STIMap ground{elevation};
    CInfluenceMap influence;
    PlatoonBombardmentTask* task=nullptr;
    explicit Driver(Case t) : reconTarget::Native(t.Scene()),plan(t) {
        sim.mMap=&ground;
        ground.SetWater(t.Water(),4.5f);
        for (int i=0;i<129*129;++i) elevation.Data()[i]=t.Height(i);
        sim.mArmies={&game.army,&game.enemy,&game.army};
        game.enemy.mConstant.mIndex=1;game.army.mVariable.mSets[2].Add(1);
        influence=CInfluenceMap(sim,game.army);
        game.army.mInfluenceMap=&influence;
        for (int i=1;i<N;++i) {
            types[i]->mDefense.mEconomyThreatLevel=t.Economy(i);
            units[i].mVariable.mTransform28.position=Vec(t.Position(i));
            units[i].mUnknown9AF=t.Disabled(i);
        }
        actor.mVariable.mTransform28.position=Vec(t.Origin());
        actor.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(t.Allowed()?~0u:0);
        if (t.ArtillerySquad()) platoon.mSquads[0]->mClass=SQUADCLASS_Artillery;
        types[0]->mAI.mGuardScanRadius=t.Radius();
        attacker.mWeapons.front()->mEnabled=false;
        Run(game.vm,"actor={}");
        Check(actor.CScriptObject::Attach(Global(game.L,"actor")));
        auto& root=*platoon.mController;
        root.mType=ESkirmishPlatoonTaskType(t.Type());
        Check(!root.Execute());
        task=dynamic_cast<PlatoonBombardmentTask*>(root.mThread->mTaskTop);
        Check(task);
        Value(Bits(task->mRange));
    }
    void Step(int j) {
        game.self.mCurrentEnemy=plan.Enemy(j)?&game.enemy:nullptr;
        strategy.mClearExpansionPosition=Vec(plan.Expansion(j));
        for (int i=0;i<16;++i) influence.mCells[i].mObserved[1].mValues[9]=plan.Score(i,j);
        auto* unit=FindBombardmentTarget(strategy,Vec(plan.Position(j+1)),32.f,Vec(plan.Origin()),plan.Radius());
        Value(unit?unit->GetId().value:0);
        Value(task->Execute());
        auto pos=task->mPosition;
        Value(Bits(pos.x));Value(Bits(pos.y));Value(Bits(pos.z));
        Report();
    }
    void Finish() {
        Close();
        U digest[4]{};
        sim.mSync.Final(digest);
        for (auto v:digest) Value(v);
    }
};
} // namespace bombardment

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return bombardment::Cases<bombardment::Driver>(argc>1?std::atoi(argv[1]):768);
}
