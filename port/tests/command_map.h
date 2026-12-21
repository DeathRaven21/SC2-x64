#pragma once
#include "cmddestination_fixture.h"
#include "ai_occupancy.h"
#include "../src/moho/CommandGuard.h"
#include "../src/moho/CommandEscort.h"
#include "../src/moho/CommandAttack.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/NavigationGoal.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/CommandDestination.h"
#include "../src/moho/CommandTaskActions.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/CommandBoarding.h"
#include "../src/moho/SimArmy.h"
#include <windows.h>

namespace destination {
using namespace Moho;
struct Native {
    struct Rules : RRuleGameRules {
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
        EntityCategory ferry,staging,rebuilder,empty;
        bool rebuilding=false;
        Rules() { rebuilder.mSet.Add(0); ferry.mSet.Add(1); staging.mSet.Add(2); }
        const EntityCategory& LookupCategory(const char* name) const override {
            if (!std::strcmp(name,"REBUILDER")) return rebuilding?rebuilder:empty;
            if (!std::strcmp(name,"MOBILE")) return ferry;
            if (!std::strcmp(name,"BENIGN")) return rebuilding?staging:empty;
            if (!std::strcmp(name,"SHIELD") || !std::strcmp(name,"DIRECTFIRE")) return empty;
            if (!std::strcmp(name,"FERRYBEACON")) return ferry;
            Check(!std::strcmp(name,"PODSTAGINGPLATFORM"));
            return staging;
        }
    } rules;
    struct Agent : NavigationAgent {
        void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
    } agent;
    struct Army : SimArmy {
        Sim* GetSim() const override { return nullptr; }
        CAiBrain* GetBrain() const override { return nullptr; }
        CArmyStats* GetStats() override { return nullptr; }
    } army;
    buildcheck::World world;
    gpg::BitArray2D bits{dim,dim};
    Sim sim;
    RUnitBlueprint bp{"mover",&rules},ferry{"ferry",&rules},staging{"platform",&rules},
                   normal{"unit",&rules};
    RUnitBlueprint* lookup[4]{&bp,&ferry,&staging,&normal};
    Unit units[actors];
    Native() {
        for (int i=1;i<4;++i) lookup[i]->mBlueprintOrdinal=i;
        sim.mRules=&rules;
        bp.mBlueprintOrdinal=0;
        world.view.reserved=&bits;
        world.paths.costs[0]=&world.land;
        for (auto& u:units) {
            u.mSim=&sim;
            world.Add(u,bp);
        }
    }
    void Begin(const Data& d) {
        world.Begin(sim,bp,d);
        world.terrain.map.SetPlayableArea(d.allowed);
        bp.mAltFootprint=world.terrain.alternate;
        bp.mAir.mCanFly=d.fly;
        BuildOccupancy::Fill(bits,{0,0,dim,dim},false);
        BuildOccupancy::Fill(bits,d.held,true);
        BuildOccupancy::Fill(bits,d.busy,true);
        agent.mCosts=d.agent==1 ? &world.water:nullptr;
        units[0].mNavigationAgent=d.agent ? &agent:nullptr;
        units[0].mReservedArea=d.held;
        units[0].mVariable.mUnknown117=d.alt;
        for (U j=0;j<actors;++j) {
            auto& u=units[j];
            auto& a=d.actor[j];
            u.mConstant.mBlueprint=lookup[j ? a.ordinal:0];
            world.Update(u,a.p);
            u.mVariable.mLayer=ELayer(a.layer);
            u.mVariable.mTransform44.position=a.moving ? Vector3{}:a.p;
            u.mVariable.mUnknown115=a.dead;
            u.mVariable.mUnknown114=a.built;
            u.mTransport=a.transport ? reinterpret_cast<IAiTransport*>(&agent):nullptr;
            u.mUnitVariable.mUnknown20=(a.attached<<14)|((!j && d.loading)<<8);
            u.mRelatedUnit.Set(a.linked ? units:nullptr);
        }
        units[0].mArmy=&army;
        army.mVariable.mUnknown10C=d.full;
        auto& fp=lookup[d.actor[1].ordinal]->mFootprint;
        std::memcpy(&fp,&d.carrier,sizeof fp);
        auto& shape=units[1].mSpatial->collision;
        shape.reset();
        if (d.shape==1) {
            draw::Box3f box{};
            std::memcpy(&box,&d.hull,sizeof box);
            shape=std::make_unique<DColPrimBox>(box,Vector3{});
        } else if (d.shape==2) {
            gpg::Sphere sphere{d.hull.center,d.hull.extent.x};
            shape=std::make_unique<DColPrimSphere>(sphere,Vector3{});
        }
        if (shape) units[1].mSpatial->bounds=shape->Bounds();
    }
    void EscortArea() {
        auto& u=units[0];
        CUnitEscortTask task;
        task.mUnit=&u;task.mSim=&sim;
        task.mEscorted.Set(units+1);
        Point(task.ReservePoint());
        Point(task.ReservePoint());
        auto r=u.mReservedArea;
        Word(r.x0);Word(r.y0);Word(r.x1);Word(r.y1);
        Word(Any(r));
        ReleaseCommandArea(u);
        task.mUnit=nullptr;
    }
    void GuardArea(U i,const Data& d) {
        auto& u=units[0];
        CUnitCommandQueue queue(&u);
        u.mCommandQueue=&queue;
        CUnitCommand cmd[3];
        Vector3 points[]={{5.25f,2,8.5f},{9.5f,3,11.25f},d.actor[1].p};
        for (U j=0;j<3;++j) {
            cmd[j].mVariable.mType=i%9==0 || j==i%4 ? UNITCOMMAND_Move:UNITCOMMAND_Guard;
            cmd[j].mTarget=SCommandTarget(points[j]);
            cmd[j].mVariable.mTarget=cmd[j].mTarget.Snapshot();
            queue.mCommands.emplace_back(cmd+j);
        }
        CUnitGuardTask task;
        task.mUnit=&u;task.mSim=&sim;
        auto q=task.RebuildGoal();Point(q);
        Point(task.RebuildGoal());
        auto r=u.mReservedArea;
        Word(r.x0);Word(r.y0);Word(r.x1);Word(r.y1);
        Word(Any(r));
        rules.rebuilding=i%2;
        bp.mAI.mGuardScanRadius=float(2+i%14);
        u.GetAttributes().mCommandCaps=RULEUCC_Repair;
        for (U j=1;j<actors;++j) {
            auto& v=units[j];
            v.mArmy=&army;
            v.mRelatedUnit.Set(nullptr);
            v.mVariable.mUnknown1C[0]=(i+j)%3?3.f:8.f;
            v.mVariable.mUnknown1C[1]=8;
        }
        task.mPosition=d.actor[1].p;
        auto* result=task.SupportTarget();
        Word(result?U(result-units):0);
        task.mUnit=nullptr;
        ReleaseCommandArea(u);
        queue.mCommands.clear();
        u.mCommandQueue=nullptr;
    }
    bool BoardAt(Pos& p,bool hull) {
        SOCellPos cell{p.x,p.z};
        bool ok=(hull ? FindHullBoardingCell:FindBoardingCell)(units[0],units[1],cell);
        p={cell.x,cell.z};
        return ok;
    }
    bool Area(Rect2i r) { return CommandAreaClear(units[0],r); }
    bool Any(Rect2i r) { return BuildOccupancy::Any(bits,r); }
    bool Clear(Pos p,U ignore) {
        return CommandUnitsClear(world.view,{p.x,p.z},units,ignore ? units+1:nullptr);
    }
    struct Attacker : IAiAttacker {
        unsigned WeaponCount() const override { return 0; }
        UnitWeapon* WeaponAt(unsigned) const override { std::abort(); }
        void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
        bool TooClose(const SCommandTarget&) const override { return true; }
    };
    struct Navigator : IAiNavigator {
        bool SetGoal(const NavigationGoal& goal,bool flag) override {
            Check(!flag);Word(goal.area.x0);Word(goal.area.y0);Word(goal.layer);return true;
        }
        void AbortMove(bool) override { std::abort(); }
        bool GetSpeedThroughGoal() const override { std::abort(); }
        void SetSpeedThroughGoal(bool) override { std::abort(); }
        EAiNavigatorStatus GetStatus() const override { std::abort(); }
    };
    void Attack(U i,const Data& d) {
        Unit& unit=units[0];
        Word(AttackPositionBlocked(unit,d.point));
        Word(AttackPositionBlocked(unit,{0,0,0}));
        Word(AttackPositionBlocked(unit,{7,0,8}));
        Attacker a;
        Navigator nav;
        CUnitAttackTargetTask t;
        t.mUnit=&unit;t.mFormation=true;t.mUnknown24=3;
        t.mTarget=SCommandTarget(d.point);
        unit.mAttacker=&a;unit.mNavigator=&nav;
        bp.mAI.mGuardScanRadius=float(2+i%14);
        Word(t.Execute());
        t.mUnit=nullptr;
        unit.mAttacker=nullptr;unit.mNavigator=nullptr;
    }
    bool Adjust(Vector3& q,const Data& d) {
        auto byAction=q;
        bool accepted=AdjustCommandDestination(units[0],q,d.excluded,d.full,d.step);
        if (d.step==0 || d.step==1) {
            auto excluded=d.excluded;
            RequireCommandActions(&sim).AdjustDestination(units[0],byAction,excluded,d.full,d.step==1);
            Check(!std::memcmp(&byAction,&q,sizeof q));
        }
        return accepted;
    }
};
} // namespace destination
