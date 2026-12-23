#include "stock_campaign_native.h"
#include "stock_campaign_user.h"
#include "stock_save_session.h"

namespace {
using namespace Moho;
using namespace stockcampaign;
using stockskirmish::Script;

unsigned VerifyCommander(Sim& sim,const stockworld::Session& view,const Mission& mission) {
    auto* L=sim.mLua;
    const char* expr="return ScenarioInfo.PLAYER_CDR:GetEntityId()";
    Require(!gpg::LoadLuaChunk(L,expr,"@commander") && !lua_pcall(L,0,1,0) && lua_isnumber(L,-1),
            "missing campaign commander");
    EntId id{unsigned(lua_tointeger(L,-1))};
    lua_pop(L,1);
    auto& unit=stockskirmish::Actor(sim,id.value);
    auto& name=unit.GetUnitBlueprint()->mBlueprintId;
    std::printf("commander %s entity %u bones %d\n",name.c_str(),id.value,int(unit.BoneCount()));
    Require(name==mission.commander && unit.mVariable.mScmResource && unit.BoneCount()>0,
            "wrong faction or missing commander model");
    auto* user=view.receiver.FindUnit(id);
    Require(user && !user->mDead && user->mQueue,"missing commander on player side");
    return id.value;
}

void Exercise(LaunchHost& host,const Mission& mission,Sim& sim,
              freshproduction::LocalClient& client,stocksave::Session& slot) {
    const bool restored=slot.Loaded();
    const auto& game=slot.Manager().mGame;
    Require(slot.Campaign() && game.mUnknown48==mission.id && game.mUnknown158==2 && game.mUnknown15C,
            "mission metadata");
    Require(sim.mArmies.size()==mission.armies,"campaign armies");
    std::printf("operation %s difficulty %d skip %d\n",game.mUnknown48.c_str(),
                game.mUnknown158,int(game.mUnknown15C));
    std::printf("%s at tick %d (%zu armies)\n",restored?"loaded":"new",sim.mTick,sim.mArmies.size());
    stockworld::Session view(sim,client,&host.prefs);
    CTaskStage tasks;
    UIWorldMeshBindings meshes(view.groups);
    meshes.context.rules=sim.mRules;
    stockworld::Session::Mission setup;
    setup.initialize=[&] { ConfigurePlayer(host,view,tasks); };
    setup.tick=[&] {
        tasks.Tick();
        if (host.screen.enabled && host.screen.ready && !host.screen.completed) {
            host.Click(*host.screen.panel,"PlayerReady");
            host.screen.Shutdown();
        }
        host.movie.Update();
    };
    setup.commander=[&]() -> UserUnit* { return nullptr; };
    view.Prepare("",{},&setup);
    std::printf("published %d view %d objectives %zu\n",sim.mTick,view.receiver.tick,view.objectives.items.size());
    slot.Restore(view);
    auto advance=[&](int tick) {
        while (sim.mTick<tick) {
            auto before=sim.mTick;
            client.Advance();
            Require(sim.mTick==before+1 && !sim.mStopped && !lua_gettop(sim.mLua) && !lua_gettop(view.L),
                    "campaign tick");
        }
    };
    if (!restored) advance(170);
    auto commander=VerifyCommander(sim,view,mission);
    Require(sim.mTick==170 && view.receiver.tick==sim.mTick,"campaign timing");
    Script(sim.mLua,R"lua(
        assert(ScenarioInfo.type=='campaign' and ScenarioInfo.Options.NoNIS)
        assert(ScenarioInfo.PLAYER_CDR and not ScenarioInfo.PLAYER_CDR:IsDead())
        assert(Scenario and Scenario.Armies and Scenario.MasterChain._MASTERCHAIN_.Markers)
    )lua");
    Require(!view.objectives.items.empty() && view.objectives.items.front()->tag=="Objective0" &&
            view.objectives.items.front()->title.find(mission.objective)==0,"campaign objective");
    std::printf("objectives %zu\n",view.objectives.items.size());
    for (auto& item:view.objectives.items)
        std::printf("%s %s %s\n",item->tag.c_str(),item->title.c_str(),item->progress.c_str());
    if (!restored) {
        std::puts("saving campaign");
        if (!slot.Save("mission.sav",view)) throw std::runtime_error(slot.LastError());
        std::puts("saved campaign");
    } else {
        advance(240);
        Require(VerifyCommander(sim,view,mission)==commander,"commander after restore");
        std::printf("resumed tick %d objectives %zu\n",sim.mTick,view.objectives.items.size());
    }
}

void Mount(const char* data) {
    auto fs=DISK_CreateFileSystem({},".");
    for (auto* key:{"bp.scd","lua.old","loc_US.scd"}) fs->AddSearchPath(key,"/",false);
    for (auto* key:{"ui.scd","fonts.scd","maps.scd"})
        fs->AddSearchPath((std::string(data)+"/"+key).c_str(),"/",false);
    DISK_SetFileSystem(std::move(fs));
}
}

int main(int argc,char** argv) {
    if (argc!=3) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        const auto& mission=Lookup(argv[2]);
        UserUnit::RegisterReflection();
        Mount(argv[1]);
        LaunchHost host;
        auto pending=host.Start(mission,true);
        pending->mInfo->AsNew()->mRandomSeed=73531;
        stockskirmish::Loading loading;
        loading.groups=&host.groups;
        loading.mountMission=[&] {
            for (auto* key:{"projectiles.scd","effects.scd"})
                DISK_GetFileSystem()->AddSearchPath((std::string(argv[1])+"/"+key).c_str(),"/",false);
        };
        auto play=[&](Sim& sim,freshproduction::LocalClient& client,stocksave::Session& slot) {
            Exercise(host,mission,sim,client,slot);
        };
        if (stocksave::Run(true,play,argv[1],nullptr,nullptr,nullptr,nullptr,{},pending.get(),loading)) return 1;
        pending.reset();
        if (stocksave::Run(true,play,argv[1],nullptr,nullptr,"mission.sav",nullptr,{},nullptr,loading)) return 1;
        std::puts("stockcheckpoint passed");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr,"stockcheckpoint: %s\n",error.what());
        return 1;
    }
}