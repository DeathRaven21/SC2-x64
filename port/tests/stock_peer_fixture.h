#pragma once
#include "rule_entities.h"
#include "../src/moho/DiskBootstrap.h"
#include "rulesdata_fixture.h"
#include "stock_simulation_native.h"
#include "stock_replay_session.h"
#include "stock_peer_session.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/Projectile.h"
#include "../src/moho/SimChecksum.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/UnitCreate.h"
#include <array>
#include <charconv>
#include <cstring>

namespace localpeer {
constexpr unsigned steps=600;
constexpr const char* filename="Battle.SC2Replay";
constexpr const char* factoryId[]={"uub0001","ucb0001"};
constexpr const char* productId[]={"uul0101","ucl0103"};

static Unit* FindBuilt(Sim& sim,unsigned side,const char* id) {
    for (auto [number,e]:sim.mEntities->ArmyRange(side)) {
        auto* u=e->AsUnit();
        if (u && !u->IsBeingBuilt() && !u->IsDead() && u->GetUnitBlueprint()->mBlueprintId==id)
            return u;
    }
    return nullptr;
}

static void Issue(CMarshaller& send,Unit& actor,unsigned side,SUnitCommand order,unsigned serial) {
    BVIntSet ids;
    ids.Add(actor.GetId().value);
    order.mId=int((side<<24)|serial);
    send.IssueCommand(ids,order,true,false);
    std::printf("sent %u id %08x actor %08x type %d\n",side,unsigned(order.mId),
                actor.GetId().value,int(order.mType));
}

// Only this process's side generates commands. A player starts a factory,
// orders a vehicle once it is complete, and moves their commander away.
struct Orders {
    unsigned side;
    unsigned submitted=0;
    void Submit(Sim& sim,CMarshaller& send) {
        // Both transports use this schedule. The first player exhausts
        // three timeouts and tries a fourth. The second still has three.
        const auto beat=sim.mBeat;
        if (side==0) {
            if (beat==110 || beat==200 || beat==230 || beat==260) send.Pause();
            if (beat==112 || beat==201 || beat==231) send.Resume();
        } else {
            if (beat==410) send.Pause();
            if (beat==412) send.Resume();
        }
        auto& actor=stockskirmish::Actor(sim,side<<20);
        if (!submitted && sim.mTick==10) {
            auto* bp=sim.mRules->FindUnit(RResId(factoryId[side]));
            Check(bp && actor.CanBuild(*bp),"commander factory capability");
            float x=side?336.f:688.f,z=side?694.f:330.f;
            BuildSite result{};
            Check(sim.mOccupancy->CanBuild(*bp,bp->mFootprint,{x,z},*sim.mResources,result,false),
                  "invalid land factory site");
            SUnitCommand order(UNITCOMMAND_BuildMobile);
            order.mBlueprint=bp;
            order.mTarget={STITARGET_Position,{0xf0000000u},{x,sim.mMap->TerrainSample(x,z),z}};
            Issue(send,actor,side,order,++submitted);
        } else if (submitted==1) {
            auto* factory=FindBuilt(sim,side,factoryId[side]);
            if (!factory) return;
            auto* bp=sim.mRules->FindUnit(RResId(productId[side]));
            Check(bp && factory->CanBuild(*bp),"factory product capability");
            SUnitCommand order(UNITCOMMAND_BuildFactory);
            order.mBlueprint=bp;
            Issue(send,*factory,side,order,++submitted);
        } else if (submitted==2) {
            auto point=actor.GetPosition();
            point.x+=side?8.f:-8.f;
            point.y=sim.mMap->SurfaceHeight(point.x,point.z);
            SUnitCommand order(UNITCOMMAND_Move);
            order.mTarget={STITARGET_Position,{0xf0000000u},point};
            Issue(send,actor,side,order,++submitted);
        }
    }
};

// The two runs independently observe production progress, order queues,
// resources and positions. Compare these separately from the engine digest.
struct Observation {
    unsigned queued[2]{},partial[2]{},seen=0,ticks=0;
    SimChecksum previous{};
    gpg::Vector3 moveStart[2]{};
    SimChecksum Inspect(Sim& sim,const SimFrame& frame) {
        const int paused=(seen==110 || seen==111 || seen==200 || seen==230)?0:
                         (seen==410 || seen==411)?1:-1;
        if (paused<0) ++ticks;
        if (seen>=110) {
            auto& players=SIM_Control(sim).players;
            const int first=seen<200?2:seen<230?1:0;
            Check(players.size()==2 && players[0].pauses==first && players[1].pauses==(seen<410?3:2),
                  "per-player timeout allowance");
        }
        Check(frame.mBeat==seen && unsigned(sim.mTick)==ticks && frame.mTick==sim.mTick &&
              sim.mBeat==seen+1,"frame or tick mismatch");
        Check(frame.mPausedBy==paused && sim.mPausedBy==paused &&
              frame.mTickComplete==(paused<0),"pause owner or completion mismatch");
        ++seen;
        Check(!lua_gettop(sim.mLua) && SIM_Control(sim).discrepancies.empty(),"sync discrepancy");
        gpg::MD5Context state;
        state.Init();
        auto add=[&](const auto& x) { state.Update(&x,unsigned(sizeof x)); };
        add(sim.mTick);
        add(sim.mCommandSequence);
        unsigned orders=0,units=0;
        for (auto [id,e]:sim.mEntities->Units()) {
            Unit* unit=e->AsUnit();
            if (!unit) continue;
            unsigned side=id>>20;
            Check(side<2 && unit->mArmy==sim.mArmies.at(side),"army ownership");
            add(id);
            ++units;
            auto& name=unit->GetUnitBlueprint()->mBlueprintId;
            state.Update(name.c_str(),unsigned(name.size()+1));
            auto p=unit->GetPosition();
            add(p.x); add(p.y); add(p.z);
            add(unit->mVariable.mUnknown64);
            add(unit->IsBeingBuilt());
            if (unit->IsBeingBuilt() && unit->mVariable.mUnknown64>0.f &&
                unit->mVariable.mUnknown64<1.f) {
                if (name==factoryId[side]) partial[side]|=1;
                if (name==productId[side]) partial[side]|=2;
            }
            if (auto* queue=unit->mCommandQueue) for (auto& item:queue->mCommands) {
                auto* c=item.Get();
                if (!c) continue;
                ++orders;
                add(c->mConstant.mId);
                add(c->mVariable.mType);
                auto target=c->mTarget.Snapshot();
                add(target.mType); add(target.mEntity.value);
                add(target.mPosition.x); add(target.mPosition.y); add(target.mPosition.z);
                auto cmd=unsigned(c->mConstant.mId);
                unsigned serial=cmd&0xffffff;
                if (serial>=1 && serial<=3 && (cmd>>24)==side) {
                    if (serial==3 && !(queued[side]&4)) moveStart[side]=p;
                    queued[side]|=1u<<(serial-1);
                }
            }
        }
        for (auto* a:sim.mArmies) {
            auto* eco=a->GetEconomy();
            Check(eco!=nullptr,"economy missing");
            for (auto value:eco->mTotals.mTotals) add(value);
            for (auto& v:eco->mTotals.mValues) { add(v.mEnergy); add(v.mMass); add(v.mResearch); }
        }
        SimChecksum result;
        state.Final(result.data());
        if (paused>=0) Check(result==previous,"orders, units or economy changed while paused");
        previous=result;
        auto& sync=SIM_Control(sim).history[frame.mBeat&127];
        std::printf("frame %u %u %u %u %s %s\n",frame.mBeat,sim.mCommandSequence,units,orders,
                    gpg::MD5Context::Hex(sync.data()).c_str(),gpg::MD5Context::Hex(result.data()).c_str());
        return result;
    }
    void Finish(Sim& sim) {
        Check(seen==steps && ticks==steps-6,"incomplete run");
        std::printf("peer pause frames %u ticks %u held %u\n",seen,ticks,seen-ticks);
        for (unsigned i=0;i<2;++i) {
            auto* factory=FindBuilt(sim,i,factoryId[i]);
            auto* vehicle=FindBuilt(sim,i,productId[i]);
            auto& actor=stockskirmish::Actor(sim,i<<20);
            auto p=actor.GetPosition();
            auto distance=std::hypot(moveStart[i].x-p.x,moveStart[i].z-p.z);
            std::printf("result %u %s %08x %s %08x queued %u partial %u moved %.3f\n",i,
                        factoryId[i],factory?factory->GetId().value:~0u,
                        productId[i],vehicle?vehicle->GetId().value:~0u,
                        queued[i],partial[i],double(distance));
            Check(factory && vehicle && distOk(distance) && queued[i]==7 && partial[i]==3,
                  "two-player results");
        }
    }
    static bool distOk(float distance) { return distance>5.f && distance<10.f; }
};

static HANDLE Handle(const char* input) {
    std::uintptr_t value=0;
    auto end=input+std::strlen(input);
    auto r=std::from_chars(input,end,value);
    Check(r.ec==std::errc{} && r.ptr==end,"invalid pipe handle");
    return reinterpret_cast<HANDLE>(value);
}
inline auto Instances() {
    return std::array<long long,8>{Entity::InstanceCount(),ActiveUnitInstances(),
        ActivePropInstances(),Projectile::InstanceCount(),CDecalHandle::InstanceCount(),
        CUnitCommand::InstanceCount(),CAiBrain::InstanceCount(),CScriptObject::InstanceCount()};
}
} // namespace localpeer
