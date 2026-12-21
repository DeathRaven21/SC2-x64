#pragma once
#include "unitspawn_native.h"
#include "unitfire_fixture.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/DamageActions.h"
#include "../src/moho/EntityClass.h"
#include "../src/moho/Projectile.h"
#include "../src/moho/ProjectileLua.h"
#include "../src/moho/WeaponLua.h"

namespace unitfire {
struct Shots : Rules {
    RProjectileBlueprint projectile{"shot",this};
    RProjectileBlueprint* FindProjectile(const RResId& id) override {
        return id.mName=="shot"?&projectile:nullptr;
    }
};
struct Driver : Native {
    Army opposing;
    CInfluenceMap opponentMap;
    Shots catalog;
    LuaInitGroups groups;
    UnitWeaponLuaBindings weapons{groups,&sim};
    ProjectileLuaBindings projectile{groups,sim};
    DamageActionBindings actions{groups,sim};
    Driver() {
        gpg::SER_RunHelpers();
        groups.sim.Apply(L);lua_settop(L,0);
        Check(ProjectileMethods().Get(L).Push());lua_setglobal(L,"projectile_methods");
        Check(UnitMethods().Get(L).Push());lua_setglobal(L,"unit_methods");
        Check(UnitWeaponMethods().Get(L).Push());lua_setglobal(L,"weapon_methods");
        Check(!vm.Run(battleScript,"@unitfire"));
        sim.mRules=&catalog;
        opposing.sim=&sim;opposing.mConstant.mIndex=1;opposing.mRecon=&opposing.recon;
        opposing.mUnitSets.resize(1);opposing.SetUnitCap(64);
        lua_getglobal(L,"other_brain");Check(opposing.brain.Attach(LuaObject(L,-1)));lua_settop(L,0);
        sim.mArmies.push_back(&opposing);
        influence=CInfluenceMap(sim,army);
        opponentMap=CInfluenceMap(sim,opposing);opposing.mInfluenceMap=&opponentMap;
        for (U i=0;i<2;++i) {
            auto& sets=sim.mArmies[i]->mVariable.mSets;
            sets[ALLIANCE_Ally].Add(i);
            sets[ALLIANCE_Enemy].Add(1-i);
        }
        auto& shell=catalog.projectile;
        shell.mSource="/projectiles/shot_proj.bp";shell.mScriptModule="/shot.lua";
        shell.mScriptClass="TypeClass";
        shell.mPhysics.mLifetime=1; shell.mPhysics.mCollideEntity=true;
        shell.mPhysics.mCollideSurface=false;
        shell.mPhysics.mUseGravity=false;shell.mPhysics.mVelocityAlign=false;
        bp.mAI.mAttacker.mInitialFireState=FIRESTATE_HoldGround;
        bp.mGeneral.mExperienceType=RULEUET_Direct;
        auto& gun=*active[0];
        gun.mProjectileId=RResId("shot");
        gun.mRateOfFire=.5f;gun.mTargetCheckInterval=.3f;
        gun.mLabel="a";gun.mMaxRadius=20;
    }
    void Test(const Sample&) { Battle([](auto,auto) {}); }
    template<class Checkpoint> void Battle(Checkpoint checkpoint) {
        Battle(checkpoint,[](auto,auto,auto,const Shot& q) { return q.Remaining(); });
    }
    template<class Checkpoint,class Impact> void Battle(Checkpoint checkpoint,Impact impact) {
        Shot q(index);
        Check(!vm.Run("ready()","@start"));
        NavigationManager manager;
        sim.mGroupPlanner=&manager;
        sim.mSync.Init();sim.mTick=int(100+30*index);
        catalog.projectile.mPhysics.mInitialSpeed=q.speed;
        bp.mDefense.mDamageReductionMultiplier=q.reduction;
        bp.mCollisionShape=ECollisionShape(q.shape);
        active[0]->mDamage=q.amount;
        active[0]->mCollideFriendly=!q.enemy;
        auto spawn=[&](Army& side,float z) {
            VTransform transform{{1,0,0,0},{q.x,14,z}};
            SUnitCreationData data{side,bp,transform,1};
            auto* unit=service.CreateUnit(data);
            Check(unit && unit->mVariable.mLayer==LAYER_Land);
            return unit;
        };
        bp.mResolvedWeapons.clear();
        auto* victim=spawn(q.enemy?opposing:army,q.goal);
        bp.mResolvedWeapons.push_back(active[0].get());
        auto* from=spawn(army,q.z);
        auto* a=static_cast<CAiAttackerImpl*>(from->mAttacker);
        Check(a && a->WeaponCount()==1);
        auto* w=a->PrimaryWeapon();
        Check(w && w->mProjectile==&catalog.projectile && !victim->mAttacker);
        Check(victim->mArmy==sim.mArmies[q.enemy]);Show(q.enemy);
        Show(from->GetId().value);Show(victim->GetId().value);
        if (!((index/5)&1)) checkpoint(from,victim);
        a=static_cast<CAiAttackerImpl*>(from->mAttacker);w=a->PrimaryWeapon();
        a->SetDesiredTarget(SCommandTarget(victim));
        if ((index/5)&1) checkpoint(from,victim);
        a=static_cast<CAiAttackerImpl*>(from->mAttacker);w=a->PrimaryWeapon();
        Projectile* p=nullptr;
        bool pending=false;
        for (U t=0;t<14;++t,++sim.mTick) {
            army.stages[2].Tick();
            Show(a->mEvent);Show(w->mAimCounter);Show(w->mTarget.mType);
            Show(w->mTask->TicksRemaining());
            if (!p) {
                auto shots=db.ByType(1);
                if (shots.begin()==shots.end()) continue;
                p=shots.begin()->second->AsProjectile();
                Check(p && p->Launcher()==from && p->mDamage==q.amount);
                Show(p->mConstant.mEntity.value);
            }
            sim.mStage958.Tick();
            Show(Raw(p->mImpactTime));Show(p->mImpactKind);Show(Raw(p->mPendingCoords.position.z));
            p->ApplyPending();
            if (pending) break;
            pending=p->mImpactTime>=0;
        }
        float remaining=impact(from,victim,p,q);
        Show(Raw(victim->mVariable.mUnknown1C[0]));
        Check(p && pending && w->mAimCounter==1 && service.ActiveCount()==3);
        Check(!vm.Run("assert(finished and damaged)","@impact"));
        Check(victim->mVariable.mUnknown1C[0]==remaining);
        auto id=p->mConstant.mEntity;
        Check(service.Retire(*p));db.Update();
        Check(service.Retire(*from));Check(service.Retire(*victim));
        db.mDeferred.clear();
        Check(!ActiveUnitInstances() && !service.ActiveCount() && !db.Find(id));
        Check(db.mEntitySets.Empty() && sim.mDirty.Empty());
        sim.mStage958.Tick();sim.mTaskStage.Tick();
        for (auto& stage:army.stages) stage.Tick();
        for (auto& stage:opposing.stages) stage.Tick();
        sim.mGroupPlanner=nullptr;
        lua_settop(L,0);lua_getglobal(L,"result");std::puts(lua_tostring(L,-1));
        lua_settop(L,0);
    }
};
} // namespace unitfire
