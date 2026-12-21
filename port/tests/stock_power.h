#pragma once
#include "localclient_native.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/ResourceId.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/SimResources.h"
#include "../src/moho/Unit.h"
#include <stdexcept>

namespace stockpower {
using namespace Moho;

struct Job {
    unsigned id;
    gpg::Vector3 site;
    int order;
    unsigned spawned=0,completed=0;
    float progress=0;
    bool partial=false;
};

// Player one is the UEF human at ARMY_1 on sc2_mp_001.
inline void Build(Sim& sim,RRuleGameRulesImpl& rules,freshproduction::LocalClient& client) {
    auto* bp=rules.FindUnit(RResId("uub0702"));
    if (!bp || !sim.mOccupancy || !sim.mResources) throw std::runtime_error("Missing construction services");
    auto canPlace=[&](gpg::Vector3 point) {
        BuildSite result{};
        return sim.mOccupancy->CanBuild(*bp,bp->mFootprint,{point.x,point.z},*sim.mResources,result,false);
    };
    Job jobs[]{{0,{662,0,351},117},{1,{656,0,332},118}};
    for (auto& j:jobs) {
        auto* e=sim.mEntities->Find(EntId{j.id});
        auto* actor=e ? e->AsUnit():nullptr;
        if (!actor || !actor->CanBuild(*bp)) throw std::runtime_error("Ineligible starting builder");
        j.site.y=sim.mMap->TerrainSample(j.site.x,j.site.z);
        if (!canPlace(j.site)) throw std::runtime_error("Occupied starting site");
    }
    while (sim.mTick<280) {
        if (sim.mTick==10) {
            for (auto& j:jobs) {
                BVIntSet selected;
                selected.Add(j.id);
                SUnitCommand order(UNITCOMMAND_BuildMobile);
                order.mId=j.order;
                order.mTarget={STITARGET_Position,{0xf0000000u},j.site};
                order.mBlueprint=bp;
                client.send.IssueCommand(selected,order,true,false);
            }
        }
        client.Advance();
        for (auto& [id,e]:sim.mEntities->Units()) {
            auto* u=e->AsUnit();
            if (!u || u->GetUnitBlueprint()!=bp) continue;
            auto p=u->GetPosition();
            for (auto& j:jobs) {
                if (p.x!=j.site.x || p.z!=j.site.z) continue;
                float f=u->mVariable.mUnknown64;
                if (f<j.progress || f>1.f) throw std::runtime_error("Unexpected build progress");
                j.progress=f;
                if (!j.spawned) j.spawned=sim.mTick;
                if (u->IsBeingBuilt()) {
                    if (f>0.f && f<1.f) j.partial=true;
                } else if (!j.completed) {
                    if (f!=1.f || u->mVariable.mUnknown1C[0]!=3000.f ||
                        u->mVariable.mUnknown1C[0]!=u->mVariable.mUnknown1C[1])
                        throw std::runtime_error("Incomplete power facility");
                    j.completed=sim.mTick;
                }
            }
        }
    }
    for (auto& j:jobs) {
        auto* e=sim.mEntities->Find(EntId{j.id});
        auto* u=e ? e->AsUnit():nullptr;
        std::printf("build %d start %u end %u partial %d progress %g occupied %d\n",
            j.order,j.spawned,j.completed,j.partial,j.progress,!canPlace(j.site));
        if (!u || !j.partial || !j.completed || j.progress!=1.f ||
            !u->mCommandQueue || u->mCommandQueue->Front() || canPlace(j.site))
            throw std::runtime_error("Mobile construction regression");
    }
}
} // namespace stockpower
