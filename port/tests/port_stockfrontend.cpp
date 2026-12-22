#include "stock_skirmish_native.h"
#include "FrontendSkirmish.h"
#include "CommandLine.h"
#include "DiskBdf.h"
#include "DoScript.h"
#include "LanguageSettings.h"
#include "Localization.h"
#include "LuaGameLibraries.h"
#include "LuaTransfer.h"
#include "SessionExit.h"
#include "SessionLaunch.h"
#include "UISceneConsole.h"
#include "UIScenePath.h"
#include "UserDumpLua.h"
#include "UserOptions.h"
#include "UserPrefsLua.h"
#include "VirtualFileSystem.h"
#include <cstdio>
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace {
using namespace Moho;
void Check(bool ok,const char* message) {
    if (!ok) throw std::runtime_error(message);
}
struct Mount {
    Mount() {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        auto* fs=DISK_GetFileSystem();
        for (auto* name:{"lua.old","loc_US.scd","ui.scd","fonts.scd"})
            fs->AddSearchPath(name,"/",false);
    }
    ~Mount() { DISK_SetFileSystem({}); }
};
struct Stock {
    Mount files;
    CommandLine command{0,nullptr};
    CUserPrefs prefs;
    UserPrefsLua bindings{prefs};
    UserDumpLua dump{prefs};
    ScriptState vm;
    lua_State* L=vm.Get();
    BasicBDFLoadInterface bdf;
    ui::SceneDisplay display;
    ui::SceneRuntime ui{bdf,display};
    SkirmishSetup maps;
    SessionPhase phase;
    SessionLaunchQueue launches{phase};
    SessionExit exit{phase};
    void Script(const char* script) {
        if (vm.Run(script,"@stockfrontend")) {
            auto* msg=lua_tostring(L,-1);
            throw std::runtime_error(msg?msg:"stock script error");
        }
    }
    Stock() {
        RegisterGameDataBindings(L);
        RegisterUserPlatform(L);
        LOC_RegisterLua(L);
        RegisterUILanguage(L);
        command.Register(L);
        bindings.Register(L);
        dump.Register(L);
        Script(R"lua(
__diskwatch={}
__language='us'
doscript('/lua/system/config.lua')
doscript('/lua/system/import.lua')
doscript('/lua/system/utils.lua')
doscript('/lua/system/repr.lua')
doscript('/lua/system/class.lua')
doscript('/lua/system/Localization.lua')
assert(type(import('/lua/ui/lobby/lobbyOptions.lua').globalOpts)=='table')
)lua");
        ui.host.width=1280;ui.host.height=720;
        ui.host.resolve=[](const char* name) {
            auto key=ui::ScenePath(name,ui::SceneWindowSuffix().c_str());
            return DISK_GetFileSystem()->Resolve(key.c_str());
        };
        ui.builtins.play=[](const char*) { return true; };
        ui.builtins.execute=[](const char*) {};
        ui.ticks.clock=[] { return 1.; };
        ui::SceneScriptHost scripts;
        scripts.state=L;
        ui.Initialize(scripts);
    }
};
struct Test : Stock {
    FrontendSkirmish frontend{ui,exit,prefs,L,maps,launches};
    MainMenu& main=frontend.main;
    SkirmishMenu& setup=frontend.setup;
    ui::ListBox::Font rows{18.f,0,{}};
    unsigned preloads=0;
    std::string warning;
    Test() {
        frontend.host.reverb=[](const char*) {};
        frontend.host.play=[](const char*,SoundHandle&) {};
        frontend.setupHost.warning=[this](const std::string& message,const std::string&) {
            warning=message;
            std::printf("warning [%s]\n",message.c_str());
        };
        frontend.setupHost.startPreload=[this](const auto&) { ++preloads; };
        frontend.setupHost.random=[](int n) { return n?1%n:0; };
        frontend.sessionHost.random=[] { return 123u; };
        frontend.sessionHost.ticks=[] { return std::int64_t(20); };
        frontend.services.elapsedTicks=[] { return 1234u; };
    }
    void Update() {
        frontend.Update(1.f/60);
        Check(lua_gettop(L)==0,"unbalanced user Lua stack");
    }
    ui::Element& Control(ui::Scene* scene,const char* name) {
        Check(scene && scene->visible && scene->active,"inactive menu");
        auto* e=scene->Find(name);
        if (!e || !e->visible || !e->enabled) throw std::runtime_error(std::string("Unavailable: ")+name);
        return *e;
    }
    void Click(ui::Scene* scene,const char* name) {
        auto& item=Control(scene,name);
        MauiEvent event;
        event.x=float((item.rect.x0+item.rect.x1)/2);
        event.y=float((item.rect.y0+item.rect.y1)/2);
        event.type=MET_ButtonPress;
        event.keyCode=1;
        auto* hit=PickSceneControl(display.scenes,int(event.x),int(event.y),false);
        std::printf("click %s kind %d hit %s\n",name,int(item.kind),hit?hit->name.c_str():"none");
        Check(hit==&item,"unreachable button");
        frontend.Dispatch(item,event);
        event.type=MET_ButtonRelease;
        frontend.Dispatch(item,event);
        Update();
    }
    void Pick(ui::ListBox& list,int index) {
        Check(index>=0 && index<list.Count(),"missing list row");
        list.font=&rows;
        list.EnsureVisible(unsigned(index));
        auto* e=list.element;
        Check(e && e->visible,"missing list");
        MauiEvent event;
        event.keyCode=1;
        event.x=float(e->rect.x0+6);
        event.y=float(e->rect.y0)+(index-int(list.first)+.5f)*rows.height;
        event.type=MET_ButtonPress;
        auto* hit=ui::PickSceneControl(display.scenes,int(event.x),int(event.y),false);
        std::printf("list %s hit %s\n",e->name.c_str(),hit?hit->name.c_str():"none");
        Check(hit==e,"unreachable list");
        frontend.Dispatch(*e,event);
        Check(list.selected==index,"list selection");
        event.type=MET_ButtonRelease;
        frontend.Dispatch(*e,event);
        Update();
    }
    void Enter() {
        Check(frontend.front.Active() && main.active && !setup.active,"main menu unavailable");
        Click(main.menu,"rb_skirmish");
        Click(main.menu,"rb_creategame");
        auto* manager=frontend.front.sessions->Current();
        Check(manager && manager->Active() && !main.active && setup.active && !main.menu->visible &&
              setup.menu->visible && setup.map && setup.initialized && setup.loaded,"skirmish panel");
        std::printf("opened %s maps %zu options %zu seats %u\n",setup.map->id.c_str(),
                    maps.Maps().size(),setup.options.size(),manager->PlayerCount());
    }
    std::unique_ptr<SessionLaunch> Exercise() {
        auto baseline=ui.actions.Size();
        Check(frontend.Initialize(),"could not open the stock scenes");
        Check(prefs.ReadInt("profile.current",0)==1 && !prefs.HasFile(),"private profile");
        std::printf("panels %zu %zu\n",main.menu->Layers().size(),setup.menu->Layers().size());
        Enter();
        Check(maps.Maps().size()==26 && setup.options.size()==9,"base map and option catalog");
        Pick(setup.mapList,1);
        Check(setup.map==&maps.Maps()[1],"map click");
        std::string selected=setup.map->id,path=setup.map->map;
        Click(setup.menu,"btn_back");
        Check(!setup.active && main.active && !frontend.front.sessions->Stored(),"back to main");
        Check(!launches.Pending(),"unexpected launch");
        Enter();
        Check(setup.map->id==selected,"restore map");
        Click(setup.menu,"p2_empty_bg");
        Pick(setup.playerList,2);
        auto* manager=frontend.front.sessions->Current();
        Check(manager && manager->PlayerCount()==2,"AI seat");
        GSMGameData snapshot;
        manager->ReadGame(snapshot);
        std::printf("roster %zu ready %d spots %d teams %u\n",snapshot.mPlayers.size(),
                    int(manager->LocalPlayer().mUnknown2D),int(snapshot.mUnknown80),manager->TeamCount());
        Check(snapshot.mPlayers.size()==2 && manager->TeamCount()==2,"opposing teams");
        Click(setup.menu,"btn_launch");
        auto* session=dynamic_cast<SCGameSessionManager*>(manager);
        Check(session && session->Launching() && preloads==1,"launch countdown");
        std::printf("countdown %f\n",double(session->Countdown()));
        frontend.Update(session->Countdown());
        Check(!launches.Pending() && session->Launching(),"countdown boundary");
        frontend.Update(1.f/60);
        auto* pending=launches.Pending();
        Check(pending && phase.phase==1 && pending->mManager.get()==manager && pending->mClients &&
              pending->mInfo && pending->mInfo->AsNew() && !setup.active,"session launch");
        auto* info=pending->mInfo->AsNew();
        Check(pending->mName==path && info->mArmies.size()==2 && info->mCommandSources.size()==1 &&
              info->mTeamInfo.size()==2 && warning.empty(),"selected scenario and roster");
        std::printf("game %s armies %zu sources %zu teams %zu\n",pending->mName.c_str(),
                    info->mArmies.size(),info->mCommandSources.size(),info->mTeamInfo.size());
        frontend.Shutdown();
        Check(!main.menu && !setup.menu && display.scenes.empty() && !ui.ticks.focus &&
              ui.actions.Size()==baseline && !frontend.front.Active(),"teardown");
        auto launch=launches.Take();
        Check(launch->mManager.get()==manager && launch->mInfo->AsNew()->mRandomSeed==1234,"launch lifetime");
        Update();
        return launch;
    }
};
void Play(SessionLaunch& pending,const char* assets) {
    using stockskirmish::Actor;
    SCM_RegisterReflection();
    SCA_RegisterReflection();
    CScmResourceFactory meshes(&ResourceManager::Get());
    CScaResourceFactory animations(&ResourceManager::Get());
    CDiskWatchHost watch;
    bindtest::Entities entities;
    DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
    auto* fs=DISK_GetFileSystem();
    for (auto* name:{"bp.scd","lua.old","loc_US.scd"}) fs->AddSearchPath(name,"/",false);
    for (auto* name:{"maps.scd","units.scd","meshes.scd","projectiles.scd","props.scd","effects.scd"}) {
        auto path=std::string(assets)+"/"+name;
        fs->AddSearchPath(path.c_str(),"/",false);
    }
    std::puts("loading rules");
    auto rules=RRuleGameRulesImpl::Create({},nullptr,{&watch});
    Check(bool(rules),"missing game rules");
    stockskirmish::Errors errors;
    auto& info=*pending.mInfo->AsNew();
    auto teams=info.mTeamInfo;
    auto scenario=info.mScenarioInfo;
    info.mMap=STIMap::LoadTerrain(pending.mName.c_str());
    Check(bool(info.mMap),"missing selected map");
    info.mUnknown6c="us";
    Check(info.mUnknown68==0,"player focus");
    SimBoot boot;
    SimInit init;
    init.mapName=pending.mName.c_str();
    SimSessionOptions options;
    options.watch=&watch;
    std::puts("begin selected session");
    boot.Launch(info,*rules,init,options);
    auto& sim=boot.State();
    Check(sim.mTick==0 && sim.mArmies.size()==2,"initial armies");
    Check(sim.mResources && !sim.mResources->Deposits().empty(),"map resources");
    Check(teams==info.mTeamInfo && scenario==info.mScenarioInfo,"replaced launch data");
    stockskirmish::Script(sim.mLua,R"lua(
        assert(Scenario and Scenario.Armies and Scenario.MasterChain._MASTERCHAIN_.Markers)
        for i=1,2 do
            assert(ArmyBrains[i]:GetCurrentUnits(categories.COMMAND)==1)
        end
    )lua");
    for (unsigned side=0;side<2;++side) {
        auto& commander=Actor(sim,side<<20);
        Check(commander.mVariable.mScmResource && commander.BoneCount()>0,"missing commander");
        auto p=commander.GetPosition();
        std::printf("start %u %s %s at %.1f %.1f\n",side,sim.mArmies[side]->mConstant.mArmyName.c_str(),
                    commander.GetUnitBlueprint()->mBlueprintId.c_str(),p.x,p.z);
    }
    {
        freshproduction::LocalClient client(sim,std::move(pending.mClients));
        client.launch=&info;
        client.initialFrame=false;
        int frames=0;
        client.onFrame=[&](const SimFrame& frame) {
            Check(frame.mTick==sim.mTick,"published tick");
            ++frames;
        };
        client.Advance();
        Check(sim.mTick==1 && frames==1,"client beat");
        std::printf("published tick %d frames %d\n",sim.mTick,frames);
    }
    boot.DestroySession();
    Check(!errors.count,"simulation callback error");
    std::puts("stockfrontend passed");
}
void Run(const char* assets) {
    Test test;
    auto pending=test.Exercise();
    Check(pending->mLocalIndex==0,"local client index");
    Play(*pending,assets);
}
} // namespace
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try { Run(argv[1]);return 0; }
    catch (const std::exception& e) { std::fprintf(stderr,"stockfrontend: %s\n",e.what());return 1; }
}