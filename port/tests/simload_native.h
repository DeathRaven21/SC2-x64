#pragma once
#include "simdrive_native.h"
#include "simload_fixture.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/CommandCallTransport.h"
#include "../src/moho/CommandLoadUnits.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace simload {
using namespace Moho;
struct Rules : RRuleGameRules {
    EntityCategory empty;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    const EntityCategory& LookupCategory(const char*) const override { return empty; }
};
struct Factory : CommandTaskFactory { using CommandTaskFactory::LoadUnits; };
struct World {
    ScriptState vm;
    lua_State* L=vm.Get();
    Rules rules;
    CAiNavigatorAir air;
    simdrive::Driver drive;
    Sim& s=drive.game.sim;
    Unit& u=drive.game.u[0];
    Unit& v=drive.game.u[1];
    CUnitCommand order;
    CUnitCommandQueue cargo{&u},carrier{&v};
    std::unique_ptr<CAiTransportImpl> p;
    gpg::BitArray2D reserved{w,h};
    SpatialDB db{w,h};
    World(const simbeat::Trial& trial,const Map& map,Cell goal,Mode mode,float range,bool route=false,bool flying=false):drive(trial,map) {
        CScriptObject::Register(L);Check(!vm.Run(script,"@pickup"));
        for (auto* a:{&u,&v}) {
            lua_getglobal(L,a==&u?"passenger":"carrier");
            Check(a->CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        }
        s.mRules=&rules;s.mLua=L;
        u.mCommandQueue=&cargo;v.mCommandQueue=&carrier;
        auto* cells=drive.manager.Paths().CreateRegions(PMT_Land_Small_Water_Surface,w,h);
        std::memset(cells,1,w*h);
        if (mode==Split) cells[goal.z*w+goal.x]=2;
        drive.Begin(0,map.start[0],goal,false,flying?&air:nullptr);
        Check(drive.terrain.SetPlayableArea({0,0,w,h}));
        drive.Begin(1,goal,map.start[0],false);
        drive.ground.Resize(w,h);drive.water.Resize(w,h);
        drive.space.reserved=&reserved;drive.space.db=&db;
        drive.bp.mTransport.mStorageRange=range;
        drive.bp.mTransport.mStorageSize=3;
        drive.bp.mTransport.mStorageSlots=4;
        drive.bp.mTransport.mMoveToPickupUnits=mode==Moving || mode==Ordered;
        drive.bp.mAI.mGuardScanRadius=mode==Moving ? 0:100;
        v.mUnknown9AF=drive.bp.mTransport.mMoveToPickupUnits;
        if (mode==Seabed) v.mVariable.mLayer=LAYER_Seabed;
        p=std::make_unique<CAiTransportImpl>(v);v.mTransport=p.get();
        if (route) {
            for (auto* unit:{&u,&v}) unit->GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(~0u);
            order.mSim=&s;order.mUnknown120=true;
            order.mUnits.Insert(&u);order.mUnits.Insert(&v);
            order.mVariable.mType=UNITCOMMAND_TransportLoadUnits;
            order.mTarget.mType=STITARGET_Entity;order.mTarget.mEntity.Set(&v);
        }
        if (mode==Manual) return;
        auto start=[&](unsigned j) {
            auto& parent=drive.command[j];
            parent.mUnit=j?&v:&u;parent.mSim=&s;
            s.mTaskStage.NewThread(&parent,false);
            if (route) {
                Check(Factory{}.CreateTask(&parent,*parent.mUnit,order)!=nullptr);
            } else if (j) {
                UnitSet set;set.Insert(&u);
                Check(Factory{}.LoadUnits(parent,set)!=nullptr);
            } else Check(CreateCallTransport(parent,&v)!=nullptr);
        };
        if (mode==First) start(0);
        start(1);
        if (mode!=First && mode!=Timeout && mode!=Seabed) start(0);
    }
    bool Tick(U frame) {
        drive.Advance(1);std::putchar('/');
        bool running=drive.command[0].mThread || drive.command[1].mThread;
        Show(drive.command[1].mResult);Show(drive.command[1].mThread!=nullptr);
        Show(v.mUnitVariable.mUnknown20);Show(p->mReserved);Show(p->CountPending());
        Show(Bits(v.GetPosition().x));Show(Bits(v.GetPosition().z));
        if (frame%8==0 || !running) {
            drive.Record(0);drive.Record(1);
            Show(Bits(p->mLoadCenter.x));Show(Bits(p->mLoadCenter.z));
            Show(Bits(p->mLoadHeading.x));Show(Bits(p->mLoadHeading.z));
        }
        Show(u.mUnitVariable.mUnknown20);Show(Bits(u.GetPosition().x));Show(Bits(u.GetPosition().z));
        Show(p->mUsed);Show(u.mUnit77C.Get()==&v);Show(p->mPendingActive);Show(u.mParent.Get()==&v);
        std::putchar('\n');return running;
    }
    bool Loaded() { return u.mUnit77C.Get()==&v; }
    void End() {
        Check(!lua_gettop(L));lua_getglobal(L,"result");std::puts(lua_tostring(L,-1));lua_settop(L,0);
        u.mVariable.mUnknown115=true;v.mTransport=nullptr;p.reset();
    }
};
} // namespace simload
