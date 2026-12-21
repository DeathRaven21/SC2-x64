#include "rule_entities.h"
#include "../src/moho/DiskBootstrap.h"
#include "rulesdata_fixture.h"
#include "stock_simulation_native.h"
#include "stock_save_session.h"
#include "../src/moho/ResearchPanel.h"
#include "../src/moho/UnitCreate.h"
#include "../src/moho/Projectile.h"
#include "../src/moho/CUnitCommand.h"
#include <array>

#include "stock_replay_session.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/SimEconomy.h"

namespace playreplay {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;


static void Steps(freshproduction::LocalClient& client,int n) {
    auto& sim=client.sim;
    for (int i=0;i<n;++i) {
        auto before=sim.mTick;
        client.Advance();
        Require(sim.mTick==before+1 && !lua_gettop(sim.mLua),"advancing local beat");
    }
}

static void Select(stockworld::Session& s,UserUnit& unit) {
    UserSelection selected;
    selected.try_emplace(&unit,&unit);
    s.orders.Select(selected,false);
    Require(s.driver.mSelection.Contains(unit.mId.value),"selected unit");
}

static UserUnit* Factory(stockworld::Session& s) {
    for (auto& item:s.receiver.Entries()) {
        auto* unit=dynamic_cast<UserUnit*>(item.second.object.get());
        if (unit && (unit->mId.value>>20)==0 && unit->mBlueprint->mBlueprintId=="uub0001"
            && !unit->mBeingBuilt && !unit->mDead) return unit;
    }
    return nullptr;
}

static void BuildFactory(stockworld::Session& s,UserUnit& commander) {
    Select(s,commander);
    Script(s.L,"mode.StartCommandMode('build',{name='uub0001'})");
    auto point=s.Aim({688,s.sim.mMap->SurfaceHeight(688,330),330});
    Require(s.input.Handle(s.event,point) && s.input.BuildDrag(),"begin factory");
    s.event.type=MET_ButtonRelease;
    s.event.modifiers=0;
    Require(s.input.Handle(s.event,point) && !s.input.BuildDrag(),"end factory");
    auto* command=commander.mQueue->Last();
    Require(command && command->Type()==UNITCOMMAND_BuildMobile,"factory prediction");
    for (int i=0;i<900 && !Factory(s);++i) Steps(s.client,1);
}


static std::string Digest(gpg::MD5Context data) {
    gpg::MD5Digest value;
    data.Final(value.data());
    return gpg::MD5Context::Hex(value.data());
}

// Record the engine's own sync digest and an independent transcript of
// live objects. Nothing here supplies input to the simulation.
static void Inspect(Sim& sim,const SimFrame&) {
    gpg::MD5Context state;
    state.Init();
    auto add=[&](const auto& x) { state.Update(&x,unsigned(sizeof x)); };
    add(sim.mTick);
    add(sim.mCommandSequence);
    unsigned units=0,orders=0;
    for (const auto& [id,entry]:sim.mEntities->Units()) {
        auto* unit=entry->AsUnit();
        if (!unit) continue;
        ++units;
        add(id);
        auto& bp=unit->GetUnitBlueprint()->mBlueprintId;
        state.Update(bp.c_str(),unsigned(bp.size()+1));
        auto p=unit->GetPosition();
        add(p.x); add(p.y); add(p.z);
        add(unit->IsBeingBuilt());
        add(unit->IsDead());
        if (auto* queue=unit->mCommandQueue) for (auto& command:queue->mCommands) {
            auto* c=command.Get();
            if (!c) continue;
            ++orders;
            add(c->mConstant.mId);
            add(c->mVariable.mType);
            add(c->mVariable.mUnknown60);
            add(c->mVariable.mUnknown64);
            add(c->mVariable.mUnknown70);
            auto target=c->mTarget.Snapshot();
            add(target.mType);
            add(target.mEntity.value);
            add(target.mPosition.x);
            add(target.mPosition.y);
            add(target.mPosition.z);
        }
    }
    for (auto* army:sim.mArmies) {
        auto* economy=army->GetEconomy();
        Require(economy,"missing replay economy");
        for (auto n:economy->mTotals.mTotals) add(n);
        for (auto& value:economy->mTotals.mValues) {
            add(value.mMass);
            add(value.mEnergy);
            add(value.mResearch);
        }
        for (auto& [id,tech]:army->mResearch) {
            add(id); add(tech.mLevel); add(tech.mFlags);
        }
    }
    std::printf("frame %d %u %u %u %s %s\n",sim.mTick,sim.mCommandSequence,units,orders,
                Digest(sim.mSync).c_str(),Digest(state).c_str());
}

static void CheckWorld(stockworld::Session& s) {
    auto& sim=s.sim;
    auto* factory=Factory(s);
    Require(factory && factory->mQueue && s.receiver.tick==sim.mTick,"lost factory");
    auto* commander=s.receiver.FindUnit({0});
    Require(commander && !commander->mQueue->First(),"outstanding move");
    unsigned built=0;
    for (auto& [id,entry]:s.receiver.Entries()) {
        auto* u=dynamic_cast<UserUnit*>(entry.object.get());
        if (u && (id>>20)==0 && !u->mBeingBuilt && u->mBlueprint->mBlueprintId=="uul0101")
            ++built;
    }
    Require(built>0,"no manufactured tanks");
    unsigned level=0;
    for (auto& [id,tech]:sim.mArmies.at(0)->mResearch)
        if (tech.mName=="ULB_REGENERATION" || tech.mName=="ULB_RADAR") level+=tech.mLevel;
    Require(level==2,"missing research");
    auto p=commander->mPosition;
    std::printf("world tick %d commander %.6f %.6f factory %u tanks %u research %u",
                sim.mTick,p.x,p.z,factory->mId.value,built,level);
    for (unsigned i=1;i<sim.mArmies.size();++i) {
        auto* brain=sim.mArmies[i]->GetBrain();
        unsigned count=0;
        for (auto& pair:sim.mEntities->Units()) if ((pair.first>>20)==i) ++count;
        Require(brain && brain->mSkirmish && count>3,"AI did not expand");
        std::printf(" army%u %u",i,count);
    }
    std::puts("");
    Require(!lua_gettop(sim.mLua),"unbalanced Lua");
}

static void Record(Sim& sim,freshproduction::LocalClient& client,stockreplay::Recorder& record,
                   const char* name) {
    Require(!record.Start("../not_a_match.SC2Replay",client),"path accepted");
    Require(!record.Start("aux.SC2Replay",client),"reserved name accepted");
    Require(!record.Start("Taken.SC2Replay",client),"existing file accepted");
    if (!record.Start(name,client)) throw std::runtime_error(record.LastError());
    stockworld::Session s(sim,client);
    s.Prepare("factory={}",[&](const SimFrame& f){ Inspect(sim,f); });
    auto* commander=s.receiver.FindUnit({0});
    Require(commander && commander->mQueue,"missing commander");
    BuildFactory(s,*commander);
    auto* factory=Factory(s);
    Require(factory && factory->mQueue,"factory not built");
    Select(s,*factory);
    Script(s.L,"IssueBlueprintCommand('BuildFactory','uul0101',5,false)");
    ResearchPanel tree(s.L,s.orders);
    tree.Load();
    Require(tree.TryResearch("ULB_REGENERATION"),"regeneration");
    Steps(client,12);
    Require(record.SaveCopy("Midpoint.SC2Replay") && !record.SaveCopy("Midpoint.SC2Replay") &&
            !record.SaveCopy("Taken.SC2Replay"),
            "save a copy without replacing");
    Select(s,*factory);
    Script(s.L,"IssueBlueprintCommand('BuildFactory','uul0002',1,false)");
    Require(tree.TryResearch("ULB_RADAR"),"radar");
    Steps(client,15);
    auto goal=commander->mPosition;
    goal.x+=8;
    SUnitCommand move(UNITCOMMAND_Move);
    move.mTarget={STITARGET_Position,{0xf0000000u},goal};
    Select(s,*commander);
    auto selection=s.orders.Selected();
    s.orders.Issue(selection,move,true,false);
    Steps(client,180);
    auto p=commander->mPosition;
    Require(std::hypot(p.x-goal.x,p.z-goal.z)<.5f,"move failed");
    CheckWorld(s);
    Require(record.Beats()==client.beat && record.Recording(),"missing recorded beats");
    if (!record.Finish()) throw std::runtime_error(record.LastError());
    Require(!record.Recording() && record.Finish() && !record.SaveCopy(name),"final recording");
}

static void Replay(Sim& sim,freshproduction::LocalClient& client,stockreplay::Playback& control) {
    auto* local=client.clients.LocalClient();
    Require(local && local->mIndex==1 && local->mCommandSource==255 && client.clients.ClientCount()==2,
            "observer slot");
    auto& match=control.Match();
    Require(match.id=="SC2_MP_001" && match.sides.size()==sim.mArmies.size(),"replay launch");
    stockworld::Session s(sim,client);
    s.Prepare("factory={}",[&](const SimFrame& f){ Inspect(sim,f); });
    using Action=ui::ReplayAction;
    Require(control.Apply(Action::Pause) && control.Paused(),"pause action");
    Require(!control.Step() && control.Beat()==10,"playback pause");
    for (int level:{-13,15,0}) {
        control.Speed(level);
        Require(control.Speed()==std::clamp(level,-10,10),"playback speed");
    }
    Require(control.Apply(Action::SpeedUp) && control.Speed()==1 &&
            control.Apply(Action::SpeedDown) && !control.Speed(),"speed actions");
    Require(control.Apply(Action::Pause) && !control.Paused(),"resume action");
    while (control.Step()) {}
    Require(control.Finished() && !control.Step() && control.Beat()==control.TotalBeats(),"replay end");
    if (control.TotalBeats()>=400) CheckWorld(s);
    Require(!control.EndRequested() && !control.Apply(Action::Pause) &&
            control.Apply(Action::End) && control.EndRequested(),"replay close");
}
} // namespace playreplay

int main(int argc,char** argv) {
    using namespace Moho;
    using namespace playreplay;
    if (argc!=4) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        UserUnit::RegisterReflection();
        const auto instances=[] {
            return std::array<long long,8>{Entity::InstanceCount(),ActiveUnitInstances(),
                ActivePropInstances(),Projectile::InstanceCount(),CDecalHandle::InstanceCount(),
                CUnitCommand::InstanceCount(),CAiBrain::InstanceCount(),CScriptObject::InstanceCount()};
        };
        auto before=instances();
        int result=0;
        std::string mode=argv[2];
        if (mode=="record" || mode=="multi") {
            stockskirmish::Match match;
            if (mode=="multi") {
                match.sides.push_back({"ARMY_3",3,2,6,"Normal"});
                match.settings["GameSpeed"]="adjustable";
                match.settings["FogOfWar"]="explored";
            }
            stockreplay::Recorder record;
            result=stocksave::Run(true,[&](Sim& sim,freshproduction::LocalClient& client,
                                           stocksave::Session&) { Record(sim,client,record,argv[3]); },
                                  argv[1],nullptr,nullptr,nullptr,&match,
                                  [&](LaunchInfoNew& info){ Require(record.Capture(info),"capture"); });
        } else if (mode=="play") result=stockreplay::Run(argv[3],Replay,argv[1]);
        else if (mode=="reject") {
            LocalReplay stream;
            Require(stream.Open(argv[3]) && !stream.Open("Short.SC2Replay") &&
                    !stream.MakeClients() && !stream.Open("Foreign.SC2Replay") &&
                    !stream.Open("BadFrame.SC2Replay"),"invalid replay accepted");
        }
        else return 2;
        Require(instances()==before,"replay lifetime");
        std::puts("released");
        return result;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Stock replay failed at %s\n",e.what());
        return 1;
    }
}
