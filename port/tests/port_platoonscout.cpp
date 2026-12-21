#include "cmdr_native.h"
#include "scout_fixture.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/PlatoonScout.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/WeaponBlueprint.h"

namespace scout {
using cmdr::Vec;
struct Native : cmdr::Native {
    struct ScoutRules : porder::Rules {
        EntityCategory ParseCategory(const char* name) override {
            Check(!std::strcmp(name,"MASSEXTRACTION"));
            EntityCategory out;
            out.mSet.Add(33);
            return out;
        }
    } rules;
    TrialData t;
    STIMap map{256,256};
    SpatialDB spatial{256,256};
    gpg::BitArray2D mask{256,256};
    BuildOccupancy space{map,mask,mask,&spatial};
    CAiReconDBImpl recon;
    ReconBlip blip;
    std::unique_ptr<SpatialEntry> entry;
    CInfluenceMap influence;
    RWeaponBlueprint weapon{"weapon",&catalog};
    CAiAttackerImpl attacker;
    AiMarkerUtility graphs;
    CPlatoon pool;
    PlatoonAirScoutTask* air=nullptr;
    PlatoonLandScoutTask* land=nullptr;

    explicit Native(TrialData trial) : cmdr::Native(cmdr::Scenario{4}),t(trial) {
        sim.mMap=&map;sim.mOccupancy=&space;sim.mGraphs=&graphs;
        sim.mRules=&rules;
        sim.mArmies={nullptr,&game.enemy,&game.army};
        game.army.mVariable.mSets[2].Add(1);
        game.enemy.mConstant.mIndex=1;
        game.army.mRecon=&recon;
        pool.mSim=&sim;pool.mArmy=&game.army;
        pool.mUniqueName="ArmyPool";pool.AddSquad(SQUADCLASS_Unassigned,"None");
        game.army.mPlatoons={&platoon,&pool};
        platoon.mSkirmishBase=&base;
        platoon.mSquads[0]->mClass=SQUADCLASS_Attack;
        actor.mVariable.mTransform28.position=Vec(t.Origin());
        actor.mUnitVariable.mMovement=ERuleBPUnitMovementType(t.Movement());
        actor.mUnitVariable.mPathMove=EPathMoveType(t.Path());
        actor.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(~0u);
        Run(game.vm,actorScript);
        Check(actor.CScriptObject::Attach(Global(game.L,"actor")));
        if (t.Armed()) {
            weapon.mTargetPathType=PMT_Count;
            auto& gun=attacker.mWeapons.emplace_back(std::make_unique<UnitWeapon>());
            gun->mBlueprint=&weapon;gun->mFlags7C=1;
            attacker.mUnit=&actor;actor.mAttacker=&attacker;
        }
        auto& enemy=units[1];
        auto v=t.Enemy();
        enemy.mArmy=&game.enemy;enemy.mVariable.mUnknown115=false;
        enemy.mVariable.mLayer=LAYER_Land;enemy.mVariable.mTransform28.position=Vec(v);
        if (t.Present()) {
            rules.empty.mSet.Add(33);recon.mBlips.emplace(2,&blip);
            entry=std::make_unique<SpatialEntry>(spatial,0x100,&enemy);
            entry->Update({{v.x-.25f,v.y-.25f,v.z-.25f},{v.x+.25f,v.y+.25f,v.z+.25f}});
        }
        influence=CInfluenceMap(sim,game.army);
        game.army.mInfluenceMap=&influence;
        influence.mCells.at(influence.Index(enemy.GetPosition())).mObserved.at(1).mValues[6]=t.Threat();
        for (U i=0;i<t.Count();++i) {
            auto a=t.At(i);
            auto& rec=strategy.mScoutPoints.emplace_back();
            rec.mPosition=Vec(a.pos);rec.mRadar=a.radar;rec.mSonar=a.sonar;rec.mLOS=a.los;
        }
        auto& tree=graphs.mTrees[t.Graph()];
        for (int i=0;i<3;++i) {
            auto name=std::to_string(i);
            auto& node=tree.mNodes[name];
            node.mName=name;node.mPosition={28.f+64.f*i,1,28};node.mValue3C=1;
            if (i<2 && !t.Broken()) node.mAdjacent.push_back(std::to_string(i+1));
        }
    }
    ~Native() {
        Check(!units[1].IUnit::mWeakHead);
        game.army.mPlatoons.clear();actor.mAttacker=nullptr;
    }
    void Begin() {
        auto& root=*platoon.mController;
        root.mType=t.Air()?ESKIRMISHPLATOONTASK_AirScout:ESKIRMISHPLATOONTASK_LandScout;
        Check(!root.Execute());
        auto* top=root.mThread->mTaskTop;
        if (t.Air()) {
            air=dynamic_cast<PlatoonAirScoutTask*>(top);
            Check(air && !air->mDestination.x);
            air->mDestination=Vec(t.Start());
        } else {
            land=dynamic_cast<PlatoonLandScoutTask*>(top);
            Check(land && land->mSearchRadius==35 && !land->mTarget.Get());
            Check(platoon.mSquads[0]->mTargetPriorities.size()==1);
            land->mDestination=Vec(t.Start());
            if (t.Tracking()) land->mTarget.Set(&units[1]);
            if (t.Lost()) units[1].mVariable.mUnknown115=true;
        }
        if (t.Busy()) { auto p=t.Start(); Move(p,false,false,6,true); }
    }
    void Tick() {
        Value(air?air->Execute():land->Execute());
        auto p=air?air->mDestination:land->mDestination;
        Show({p.x,p.y,p.z});Value(land && land->mTarget.Get()==&units[1]);
        Value(actor.mPlatoon==&pool);Value(Bits(graphs.mGraphDistance));
        std::printf("%s ",platoon.mTextD8.c_str());
        for (auto& rec:strategy.mScoutPoints) Value(rec.mSonar);
        Run(game.vm,"result=tostring(actor.clears)");
        std::printf("clears=%s ",Result(game.vm).c_str());
        Check(!lua_gettop(game.L));
    }
};
} // namespace scout
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return scout::Cases<scout::Native>(argc>1?std::atoi(argv[1]):512);
}
