#pragma once
#include "projectile_world.h"
#include "weaponshot_fixture.h"
#include "../src/moho/SimSpawn.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/WeaponBlueprint.h"
#include "../src/moho/WeaponLua.h"
#include "../src/moho/UnitWeapon.h"

namespace projlaunch {
struct Service final : SimSpawnService {
    Unit* ConstructUnit(const SUnitCreationData&) override { std::abort(); }
};
struct WeaponWorld : NativeWorld {
    LuaInitGroups groups;
    UnitWeaponLuaBindings methods{groups};
    Service service;
    RWeaponBlueprint blueprint{"weapon",&spec};
    UnitWeapon w;
    void Bind() {
        for (auto* f=groups.sim.First();f;f=f->Next())
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        groups.sim.Apply(L);
        lua_settop(L,0);
        Check(!vm.Run(initWeapon,"@weapon"));
        lua_getglobal(L,"weapon");
        Check(w.CScriptObject::Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        sim.mSpawn=&service;
        unit.mSizeY=4.f;
        w.mSim=&sim;w.mBlueprint=&blueprint;w.mUnit=&owner;
        w.mAttributes.mDamageType="Pierce";
    }
    void Tick() {
        CAiAttackerImpl attacker;
        owner.mAttacker=w.mAttacker=&attacker;
        owner.GetAttributes().mFireState=FIRESTATE_HoldGround;
        w.mFlags7C=9;w.mEnabled=w.mAimReady=w.mTrajectoryClear=true;
        w.mAttributes.mRateOfFire=2;w.mAttributes.SetMaxRadius(100);w.mAttributes.mMaxHeightDiff=100;
        CTaskStage clock;
        w.mTask=std::make_unique<CFireWeaponTask>(w);
        clock.NewThread(w.mTask.get(),false);
        clock.Tick();Show(w.mTask->TicksRemaining());clock.DestroyThreads();
        w.mTask.reset();
        owner.mAttacker=w.mAttacker=nullptr;
    }
};
} // namespace projlaunch
