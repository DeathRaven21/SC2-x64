#pragma once
#include "attack_path_host.h"
#include "classic_platoon_fixture.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/PlatoonTransportTask.h"
#include "../src/moho/PlatoonCarrierBuild.h"
#include "../src/moho/WeaponBlueprint.h"

namespace classic {
using namespace aibrain64;
using cmdr::Vec;
struct Native : attackPath::Native {
    struct Rules : porder::Rules {
        Scenario t{};
        int rank=0;
        const EntityCategory& LookupCategory(const char* name) const override {
            if (t.kind>=4 && t.kind<=6) std::printf("[%s] ",name);
            if (std::strcmp(name,"CARRIER")==0) return capture;
            return porder::Rules::LookupCategory(name);
        }
        EntityCategory ParseCategory(const char* name) override {
            std::printf("[%s] ",name);
            EntityCategory out;
            if (t.Match(rank++)) out.mSet.Add(34);
            return out;
        }
    } rules;
    struct Attack : CAiAttackerImpl {
        unsigned clears=0;
        void SetDesiredTarget(const SCommandTarget& target) override {
            Check(target.mType==STITARGET_None);
            ++clears;
        }
    } attacker;
    Scenario t;
    CPlatoon peer;
    std::unique_ptr<SpatialEntry> extra;
    RWeaponBlueprint bp{"armed",&catalog};
    RootPlatoonTask& root=*platoon.mController;
    explicit Native(Scenario s) : attackPath::Native(s.Scene()),t(s) {
        rules.t=s;rules.empty=catalog.empty;rules.carriers=catalog.carriers;
        if (t.HasCarrier()) rules.capture.mSet.Add(32);
        sim.mRules=&rules;
        bp.mTargetPathType=PMT_Count;
        auto& gun=attacker.mWeapons.emplace_back(std::make_unique<UnitWeapon>());
        gun->mBlueprint=&bp;gun->mUnit=&actor;gun->mEnabled=true;
        gun->mAttributes.SetMaxRadius(t.Range());gun->mFlags7C=t.Armed()?127:0;
        attacker.mPrimary=gun.get();attacker.mUnit=&actor;actor.mAttacker=&attacker;
        actor.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(t.Allowed()?~0u:0);
        platoon.mSquads[0]->mClass=ESquadClass(t.Squad());
        if (t.Candidate()) {
            auto& candidate=units[2];
            candidate.mVariable.mUnknown115=false;
            candidate.mVariable.mLayer=LAYER_Land;
            candidate.mArmy=&game.enemy;
            auto p=Vec(t.Target());
            candidate.mVariable.mTransform28.position=p;
            rules.empty.mSet.Add(34);
            recon.mBlips.emplace(3,&blip);
            extra=std::make_unique<SpatialEntry>(spatial,0x100,&candidate);
            extra->Update({{p.x-.25f,p.y-.25f,p.z-.25f},{p.x+.25f,p.y+.25f,p.z+.25f}});
        }
        root.mType=ESkirmishPlatoonTaskType(t.kind);
        if (t.Merge()) {
            strategy.mDifficulty=3;
            peer.mArmy=&game.army;peer.mSim=&sim;
            peer.mController=std::make_unique<RootPlatoonTask>(peer);
            peer.mController->mType=root.mType;
            peer.mFlag12F=true;
            auto& u=units[3];
            u.mVariable.mUnknown115=false;
            u.mVariable.mTransform28.position=Vec(attackPath::start);
            u.mUnitVariable.mPathMove=actor.mUnitVariable.mPathMove;
            u.mUnitVariable.mMovement=actor.mUnitVariable.mMovement;
            types[3]->mTransport.mStorageSize=-1;
            types[3]->mAI.mGuardScanRadius=0;
            peer.Assign(u,SQUADCLASS_Attack);
            game.army.mPlatoons={&platoon,&peer};
        }
        Check(!root.Execute());
        Value(platoon.mFlag12F);Value(platoon.mSquads[0]->mTargetPriorities.size());
    }
    void TraceCommands() {
        Value(attacker.clears);
        Value(units[3].mPlatoon==&platoon);
        peer.mFlag12F=false;
        Report();
    }
    bool CarrierBuild(PlatoonTask* parent) {
        auto* top=root.mThread->mTaskTop;
        if (top==parent) return false;
        auto* child=dynamic_cast<PlatoonCarrierBuildTask*>(top);
        Check(child && child->mCarrier.Get()==&actor);
        std::printf("Build ");
        return true;
    }
    bool Lift(PlatoonTask* parent) {
        auto* top=root.mThread->mTaskTop;
        if (top==parent) return false;
        auto* lift=dynamic_cast<PlatoonTransportTask*>(top);
        Check(lift);
        std::printf("L ");
        Show(lift->mGoal);Show(lift->mPickup);Show(lift->mBase);
        return true;
    }
    void Finish() {
        peer.mController.reset();
        Close();
        actor.mAttacker=nullptr;
    }
};
} // namespace classic
