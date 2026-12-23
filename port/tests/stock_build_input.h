#pragma once
#include "stock_world_input.h"
#include "../src/moho/UIBuildDragger.h"

namespace stockbuild {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;

constexpr const char* setup=R"lua(
engineer={}
-- Preserve both PC notifications. After placing the order the dragger
-- clears its builders and reports an empty command (0xa22b47..0xa22ba0).
local notify,events=UIIssuedCommand
function UIIssuedCommand(command)
    if events then table.insert(events,command) end
    return notify(command)
end
function choosePower(builder)
    local selected=GetSelectedUnits()
    assert(selected[1]==builder and not selected[2] and not mode.GetCommandMode())
    local _,_,builds=GetUnitCommandData(selected)
    local offered=false
    for _,id in ipairs(EntityCategoryGetUnitList(builds)) do
        if id=='uub0702' then offered=true end
    end
    assert(offered,'power generator missing from selected builder')
    events={}
    mode.StartCommandMode('build',{name='uub0702'})
    assert(mode.GetCommandMode()=='build')
end
function checkBuild(builder,x,z)
    assert(#events==2 and events[2]==issued)
    assert(issued.CommandType=='None' and issued.Blueprint=='' and issued.Clear)
    local issued=events[1]
    events=nil
    assert(issued.CommandType=='BuildMobile' and issued.Blueprint=='uub0702')
    assert(issued.Units[1]==builder and not issued.Units[2] and issued.Clear)
    assert(issued.Target.Type=='Position')
    assert(issued.Target.Position[1]==x and issued.Target.Position[3]==z)
    assert(not mode.GetCommandMode())
end
)lua";

template<class Observe>
void WithSession(Sim& sim,freshproduction::LocalClient& client,Observe observe) {
    auto* bp=sim.mRules->FindUnit(RResId("uub0702"));
    Require(bp && sim.mOccupancy && sim.mResources,"missing UEF build services");
    stockworld::Session s(sim,client);
    s.Prepare(setup);
    auto* engineer=s.receiver.FindUnit({1});
    Require(engineer,"engineer missing from player frames");
    s.Attach(*engineer,"engineer");
    auto& input=s.input;
    auto& event=s.event;

    struct Job {
        unsigned id;
        gpg::Vector3 site;
        const char *choose,*check;
        int command=-1;
        bool queued=false,confirmed=false,partial=false;
        unsigned spawned=0,completed=0;
        float progress=0;
    } jobs[]{
        {0,{662,0,351},"choosePower(commander)","checkBuild(commander,662,351)"},
        {1,{656,0,332},"choosePower(engineer)","checkBuild(engineer,656,332)"}
    };
    auto available=[&](gpg::Vector3 p) {
        BuildSite site{};
        return sim.mOccupancy->CanBuild(*bp,bp->mFootprint,{p.x,p.z},*sim.mResources,site,false);
    };
    for (auto& job:jobs) {
        auto* unit=s.receiver.FindUnit({job.id});
        auto& actor=stockskirmish::Actor(sim,job.id);
        Require(unit && actor.CanBuild(*bp),"builder eligibility");
        s.Select(*unit);
        Script(s.L,job.choose);

        job.site.y=sim.mMap->TerrainSample(job.site.x,job.site.z);
        Require(available(job.site),"occupied starting site");
        auto point=s.Aim(job.site);
        Require(!point.target.Get(),"generator hit another object");
        Require(input.Handle(event,point) && input.BuildDrag() && !input.SelectionDrag() &&
                input.primary.event.kind==WorldOrderEvent::Place &&
                input.primary.event.blueprint==bp,"begin build gesture");
        event.type=MET_ButtonRelease;event.modifiers=0;
        Require(input.Handle(event,point) && !input.BuildDrag(),"complete build gesture");
        Script(s.L,job.check);
        auto* order=unit->mQueue ? unit->mQueue->Last():nullptr;
        Require(order && order->Type()==UNITCOMMAND_BuildMobile && order->Contains(*unit) &&
                order->mConstant.mBlueprint==bp && order->mPending,"missing local build prediction");
        job.command=order->mConstant.mId;
        Require(s.db.Find(job.command)==order && actor.mCommandQueue && !actor.mCommandQueue->Front(),
                "premature command delivery");
        Require(!lua_gettop(s.L),"UI stack after issuing");
    }
    Require(jobs[0].command!=jobs[1].command,"duplicate command ID");
    while (sim.mTick<280) {
        client.Advance();
        for (auto& job:jobs) {
            auto* unit=s.receiver.FindUnit({job.id});
            auto& actor=stockskirmish::Actor(sim,job.id);
            if (auto* order=unit->mQueue->First();order && !order->mPending) {
                Require(order==s.db.Find(job.command) && order->Type()==UNITCOMMAND_BuildMobile &&
                        order->Contains(*unit),"wrong player build acknowledgement");
                job.confirmed=true;
            }
            if (auto* c=actor.mCommandQueue->Front()) {
                Require(c->mConstant.mId==job.command && c->mConstant.mBlueprint==bp &&
                        c->mVariable.mType==UNITCOMMAND_BuildMobile,"wrong simulation build order");
                job.queued=true;
            }
        }
        for (auto& [id,e]:sim.mEntities->Units()) {
            auto* unit=e->AsUnit();
            if (!unit || unit->GetUnitBlueprint()!=bp) continue;
            auto p=unit->GetPosition();
            for (auto& job:jobs) {
                if (p.x!=job.site.x || p.z!=job.site.z) continue;
                float f=unit->mVariable.mUnknown64;
                Require(f>=job.progress && f<=1,"nonmonotonic build progress");
                job.progress=f;
                if (!job.spawned) job.spawned=sim.mTick;
                if (unit->IsBeingBuilt()) {
                    if (f>0 && f<1) job.partial=true;
                } else if (!job.completed) {
                    Require(f==1 && unit->mVariable.mUnknown1C[0]==3000 &&
                            unit->mVariable.mUnknown1C[1]==3000,"incomplete power facility");
                    job.completed=sim.mTick;
                }
            }
        }
    }
    for (auto& job:jobs) {
        auto* unit=s.receiver.FindUnit({job.id});
        auto& actor=stockskirmish::Actor(sim,job.id);
        Require(unit && job.queued && job.confirmed && job.partial && job.completed &&
                !unit->mQueue->First() && !actor.mCommandQueue->Front() &&
                !s.db.Find(job.command) && !available(job.site),"mobile construction did not retire");
        std::printf("power %s order %d site %g %g start %u end %u tick %d\n",
                    unit->mBlueprint->mBlueprintId.c_str(),job.command,job.site.x,job.site.z,
                    job.spawned,job.completed,sim.mTick);
    }
    observe(s);
}

inline void Run(Sim& sim,freshproduction::LocalClient& client) {
    WithSession(sim,client,[](stockworld::Session&){});
}
} // namespace stockbuild
