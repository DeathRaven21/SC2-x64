#include "skirm_idle_native.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/UnitWeapon.h"
#include "skirmplans_fixture.h"
#include "../src/moho/PlatoonBlueprint.h"
#include "../src/moho/PlatoonBombardment.h"
#include "../src/moho/PlatoonGuard.h"
#include "../src/moho/PlatoonLandAttack.h"
#include "../src/moho/PlatoonNUC.h"
#include "../src/moho/PlatoonNanite.h"
#include "../src/moho/PlatoonNeuralAir.h"
#include "../src/moho/PlatoonNeuralSurface.h"
#include "../src/moho/PlatoonScout.h"
#include "../src/moho/PlatoonSilo.h"
#include "../src/moho/PlatoonStructure.h"
#include "gpg/Log.h"

namespace skirmplans {
using namespace aibrain64;
struct Log final : gpg::LogTarget {
    void OnMessage(int,const std::string& s,const std::vector<std::string>&,int) override {
        std::puts(s.c_str());
    }
};
struct Catalog final : aibrain64::Catalog {
    const Record& record;
    RPlatoonBlueprint platoon;
    explicit Catalog(const Record& r) : record(r),platoon(r.pattern,this) {}
    RPlatoonBlueprint* FindPlatoon(const RResId& id) override {
        std::printf("[%s]",id.mName.c_str());
        return &platoon;
    }
    EntityCategory ParseCategory(const char* key) override {
        int i=record.Index(key);
        Check(i>=0 || record.launch);
        std::printf("{%s}",key);
        EntityCategory out;
        out.mSet.Add(32+i);
        return out;
    }
};
struct Native final : skirmidle::Native,PlatoonTaskFactory {
    const Record& record;
    Catalog catalog;
    RAiSkirmishFormBlueprint spec;
    RUnitBlueprint bp2{"other",&catalog};
    Unit members[24];
    AiMarkerUtility graphs{&sim};
    CAiAttackerImpl attacker;
    static ESkirmishPlatoonTaskType Task(const std::string& key) {
        if (key=="-") return NoPlatoonTask;
        for (U i=0;i<38;++i) {
            auto t=ESkirmishPlatoonTaskType(i);
            if (SkirmishTaskName(t)==key) return t;
        }
        std::abort();
    }
    explicit Native(const Record& r) : skirmidle::Native({1},false),record(r),catalog(r),spec(r.id,&catalog) {
        sim.mRules=&catalog;
        sim.mGraphs=&graphs;
        base.mPosition={10.f,0.f,5.f};base.mState->mRadius=12.f;
        item.mBrain=&game.self;item.mCount=0;
        item.mBlueprint=&spec;item.mName=r.id;item.mBaseName="Home";item.mActions=nullptr;
        strategy.mUseAlternateBehaviors=r.change;
        spec.mPlatoonTemplate=r.pattern;
        spec.mPlatoonBehavior=Task(r.primary);
        spec.mAlternatePlatoonBehavior=Task(r.alternate);
        bp.mBlueprintOrdinal=32;bp2.mBlueprintOrdinal=33;
        auto* pool=army.MakePlatoon("","");
        pool->mUniqueName="ArmyPool";
        U j=0;
        for (U i=0;i<r.squads.size();++i) {
            auto& s=r.squads[i];
            catalog.platoon.mGlobalSquads.push_back({s.category,s.min,s.max,s.role,s.formation});
            for (int k=0;k<r.Members(s);++k,++j) {
                auto& u=members[j];
                u.mConstant.mEntity.value=j+1;u.mConstant.mBlueprint=i?&bp2:&bp;
                u.mSim=&sim;u.mArmy=&army;
                u.mVariable.mTransform28.position={10.f+j*.25f,0.f,5.f};
                pool->Assign(u,SQUADCLASS_Unassigned);
            }
        }
        Check(j==r.count);
        if (r.launch && r.primary=="RogueNanite") {
            attacker.mUnit=&members[0];
            auto& gun=attacker.mWeapons.emplace_back(std::make_unique<UnitWeapon>());
            gun->mAttributes.mDamage=r.change ? 200.f:300.f;
            members[0].mAttacker=&attacker;
        }
    }
    void Start(RootPlatoonTask& owner,ESkirmishPlatoonTaskType kind) override {
        Check(&owner==army.mPlatoons[1]->mController.get() && !owner.mPhase);
        std::printf("P%u ",U(kind));
    }
    static const char* Name(PlatoonTask& task) {
        if (dynamic_cast<PlatoonBaseGuardTask*>(&task)) return "GuardBase";
        if (dynamic_cast<PlatoonExpansionGuardTask*>(&task)) return "LandGuardExpansion";
        if (dynamic_cast<PlatoonLandAttackTask*>(&task)) return "LandAttack";
        if (dynamic_cast<PlatoonAirScoutTask*>(&task)) return "AirScout";
        if (dynamic_cast<PlatoonLandScoutTask*>(&task)) return "LandScout";
        if (dynamic_cast<PlatoonBombardmentTask*>(&task)) return "Bombardment";
        if (dynamic_cast<PlatoonRogueNaniteTask*>(&task)) return "RogueNanite";
        if (dynamic_cast<PlatoonMagnetTask*>(&task)) return "Magnet";
        if (dynamic_cast<PlatoonMassFabTask*>(&task)) return "MassFab";
        if (dynamic_cast<PlatoonAegisTask*>(&task)) return "Aegis";
        if (dynamic_cast<PlatoonIlluminatorTask*>(&task)) return "Illuminator";
        if (dynamic_cast<PlatoonShieldMelterTask*>(&task)) return "ShieldMelter";
        if (dynamic_cast<PlatoonNukeTask*>(&task)) return "Nuke";
        if (dynamic_cast<PlatoonAntiNukeTask*>(&task)) return "AntiNuke";
        if (dynamic_cast<PlatoonNUCTask*>(&task)) return "NUC";
        if (dynamic_cast<PlatoonNeuralAirTask*>(&task)) return "NeuralAirAttack";
        if (auto* s=dynamic_cast<PlatoonNeuralSurfaceTask*>(&task))
            return s->mOrders.mNaval?"NeuralNavalAttack":"NeuralLandAttack";
        std::abort();
    }
    void FormPlan() {
        item.Form(game.self);
        Check(army.mPlatoons.size()==(record.scarce ? 1u:2u));
        if (record.scarce) {
            Check(!item.mStarts);
            std::printf(" denied");
        } else {
            auto* p=army.mPlatoons[1];
            auto* root=p->mController.get();
            Check(p->mItem==&item && item.mStarts==1 && root);
            for (U i=0;i<record.count;++i) Check(members[i].mPlatoon==p);
            std::printf(" %u %u ",record.count,U(root->mType));
            if (!record.launch) root->mFactory=this;
            Check(!root->Execute());
            if (record.launch) {
                auto* task=dynamic_cast<PlatoonTask*>(root->mThread->mTaskTop);
                Check(task && task!=root && task->mPlatoon==p);
                if (auto* nanite=dynamic_cast<PlatoonRogueNaniteTask*>(task))
                    Check(nanite->mThreshold==(record.change ? 60.f:90.f));
                std::printf(" %s %u %u %u",Name(*task),U(task->mPhase),U(root->mPhase),U(p->mFlag12F));
            }
        }
        for (U i=0;i<record.count;++i) army.RemoveFromPlatoon(members[i]);
    }
};
} // namespace skirmplans
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    Moho::MARKER_RegisterReflection();
    Moho::AI_LUA_RegisterEnums();
    skirmplans::Log logger;
    gpg::GetLogBuffer()->AddTarget(&logger);
    int result=skirmplans::Cases<skirmplans::Native>(argc,argv);
    gpg::GetLogBuffer()->RemoveTarget(&logger);
    return result;
}
