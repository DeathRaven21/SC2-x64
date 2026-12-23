#pragma once
#include "stock_skirmish_native.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/Prop.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/UnitCommand.h"

namespace stockreclaim {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;

inline void Collect(Sim& sim,freshproduction::LocalClient& client) {
    stockskirmish::PublishFrames(sim,client);
    auto& engineer=stockskirmish::Actor(sim,1);
    auto& econ=*sim.mArmies.at(0)->GetEconomy();
    auto* L=sim.mLua;
    for (int step=0;step<20;++step) client.Advance();
    auto income=econ.mTotals.mValues[1];
    std::printf("baseline %.8g %.8g\n",income.mMass,income.mEnergy);
    for (bool wreck:{false,true}) {
        auto site=engineer.GetPosition();
        site.x-=8;
        if (wreck) site.z-=6;
        site.y=sim.mMap->TerrainSample(site.x,site.z);
        char lua[256];
        std::snprintf(lua,sizeof lua,"testRadar=assert(CreateUnit('uub0301',1,%.9g,%.9g,%.9g))",
                      site.x,site.y,site.z);
        Script(L,lua);
        for (int step=0;step<10;++step) client.Advance();
        lua_getglobal(L,"testRadar");
        auto* radar=Unit::Require(L,-1);
        lua_pop(L,1);
        auto id=radar->GetId();
        auto debris=[&]() -> Prop* {
            for (auto& [key,e]:sim.mEntities->Entries()) {
                auto* p=e ? e->AsProp():nullptr;
                if (!p || p->mUnknown1A1 || p->mVariable.mUnknown115 || p->mReclaimMass<=1) continue;
                auto& pos=p->mVariable.mTransform28.position;
                if (std::hypot(pos.x-site.x,pos.z-site.z)<1) return p;
            }
            return nullptr;
        };
        Entity* target=radar;
        if (wreck) {
            Script(L,"testRadar:Kill()");
            for (int step=0;step<250 && !debris();++step) client.Advance();
            auto* prop=debris();
            Require(prop && prop->mReclaimMass==20 && !prop->mReclaimEnergy &&
                    prop->mVariable.mUnknown1C[0]==900 && prop->mVariable.mUnknown1C[1]==1000,
                    "radar wreckage");
            target=prop;
            std::printf("wreck %u mass %.7g energy %.7g hp %.7g max %.7g\n",
                        prop->mConstant.mEntity.value,prop->mReclaimMass,prop->mReclaimEnergy,
                        prop->mVariable.mUnknown1C[0],prop->mVariable.mUnknown1C[1]);
        } else {
            Script(L,"testRadar:SetHealth(testRadar,500)");
            Require(radar->mVariable.mUnknown1C[0]==500 && radar->mVariable.mUnknown1C[1]==1000,
                    "damaged radar");
        }
        auto tid=target->mConstant.mEntity;
        auto alive=[&](EntId key) {
            auto* e=sim.mEntities->Find(key);
            // Check both death flags as well as removal from the entity index.
            return e && !e->mUnknown1A1 && !e->mVariable.mUnknown115;
        };
        BVIntSet selected;
        selected.Add(engineer.GetId().value);
        SUnitCommand order(UNITCOMMAND_Reclaim);
        order.mId=wreck?191:190;
        order.mTarget=SCommandTarget(target).Snapshot();
        client.send.IssueCommand(selected,order,true,false);
        // Accumulate actual income independently of the idle commander.
        // Simulate the stored balance in the same per-beat float precision.
        auto expected=econ.mTotals.mValues[0],idle=expected;
        float mass=0,energy=0;
        int start=sim.mTick;
        bool queued=false,finished=false;
        for (int step=0;step<450;++step) {
            client.Advance();
            auto tick=econ.mTotals.mValues[1];
            mass+=tick.mMass-income.mMass;
            energy+=tick.mEnergy-income.mEnergy;
            idle.mMass+=income.mMass;
            idle.mEnergy+=income.mEnergy;
            expected.mMass+=tick.mMass;
            expected.mEnergy+=tick.mEnergy;
            auto& stored=econ.mTotals.mValues[0];
            Require(stored.mMass==expected.mMass && stored.mEnergy==expected.mEnergy,
                    "per-tick reclaim balance");
            if (finished) break; // Include the final income publication.
            auto* command=engineer.mCommandQueue->Front();
            if (command && command->mVariable.mType==UNITCOMMAND_Reclaim) queued=true;
            finished=queued && !command;
        }
        auto after=econ.mTotals.mValues[0];
        std::printf("collect %s start %d end %d queue %d mass %.8g energy %.8g stored %.8g %.8g radar %d debris %d\n",
                    wreck?"wreck":"radar",start,int(sim.mTick),int(queued),mass,energy,
                    after.mMass-idle.mMass,after.mEnergy-idle.mEnergy,
                    int(alive(id)),int(bool(debris())));
        // A UEF radar costs 100 mass. The wreck contains 20% of that
        // at 90% health. Dismantling the damaged unit also collects its wreck.
        Require(std::fabs(mass-18.f)<.001f && !energy,"reclaim yield");
        Require(finished && !engineer.IsDead() && !engineer.mCommandQueue->Front() &&
                !alive(tid) && !alive(id) && !debris() && !lua_gettop(L),
                "completed reclaim");
        Script(L,"testRadar=nil");
    }
}
} // namespace stockreclaim
