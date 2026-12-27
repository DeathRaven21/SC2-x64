#include "stock_frontend_native.h"
#include "../src/moho/SteamMapPacks.h"
#include "LuaTable.h"
#include "UISceneScrollBar.h"
#include <cstring>
#include <initializer_list>
#include <set>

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
struct Test : stockfrontend::Context {
    FrontendSkirmish frontend{ui,exit,prefs,L,maps,launches};
    MainMenu& main=frontend.main;
    SkirmishMenu& setup=frontend.setup;
    ui::ListBox::Font rows{18.f,0,{}};
    unsigned preloads=0;
    std::string warning;
    explicit Test(CUserPrefs* profile=nullptr):stockfrontend::Context(profile) {
        ui.ticks.clock=[] { return 1.; };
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
    void ScrollMaps() {
        auto& ctrl=Control(setup.menu,"mapsel_scrollbar");
        auto& bar=ctrl.style.widget.Scroll();
        auto& list=setup.mapList;
        list.font=&rows;
        list.ToStart();
        const unsigned visible=list.Visible();
        Check(bar.target==list.element && visible>1 && int(visible)<list.Count(),"map scroll target");
        MauiEvent event;
        event.x=float((ctrl.rect.x0+ctrl.rect.x1)/2);
        event.y=float(ctrl.rect.y0+2);
        auto* hit=ui::PickSceneControl(display.scenes,int(event.x),int(event.y),false);
        Check(hit==&ctrl,"unreachable map scroll thumb");
        event.type=MET_WheelRotation;
        event.wheelRotation=-120;
        frontend.Dispatch(ctrl,event);
        Check(list.first==1,"wheel down");
        event.wheelRotation=120;
        frontend.Dispatch(*list.element,event);
        Check(!list.first,"list wheel up");
        event.type=MET_ButtonPress;
        event.keyCode=1;
        frontend.Dispatch(ctrl,event);
        Check(ui.host.capture==&ctrl && bar.dragging,"scrollbar capture");
        event.type=MET_MouseMotion;
        event.y=float(ctrl.rect.y1+50);
        frontend.Dispatch(*ui.host.capture,event);
        Check(list.first==unsigned(list.Count())-visible,"dragged map list to bottom");
        event.type=MET_ButtonRelease;
        frontend.Dispatch(*ui.host.capture,event);
        Check(!ui.host.capture && !bar.dragging,"scrollbar release");
        list.ToStart();
        event.type=MET_ButtonPress;
        event.y=float(ctrl.rect.y1-5);
        frontend.Dispatch(ctrl,event);
        Check(list.first==visible,"map page down");
        event.y=float(ctrl.rect.y0+2);
        frontend.Dispatch(ctrl,event);
        Check(!list.first,"map page up");
        std::printf("map scroll passed %u visible of %d\n",visible,list.Count());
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
    void PackRows(bool expansion) {
        // IDs from the PC skirmish scenarios. Map titles are sorted after
        // localization, so also check each visible row against that order.
        std::set<std::string> expected{
            "sc2_mp_001","sc2_mp_002","sc2_mp_003","sc2_mp_004","sc2_mp_005","sc2_mp_006","sc2_mp_007",
            "sc2_mp_101","sc2_mp_102","sc2_mp_103","sc2_mp_104","sc2_mp_105","sc2_mp_106",
            "sc2_mp_201","sc2_mp_202","sc2_mp_203","sc2_mp_204","sc2_mp_205","sc2_mp_206",
            "sc2_mp_301","sc2_mp_302","sc2_mp_303","sc2_mp_304","sc2_mp_304_1k","sc2_mp_305","sc2_mp_306"};
        if (expansion) expected.insert({
            "sc2_d1_001","sc2_d1_002","sc2_d1_003","sc2_d1_101","sc2_d1_101_1k","sc2_d1_102",
            "sc2_d1_201","sc2_d1_201_1k","sc2_d1_202","sc2_d1_301"});
        Check(maps.Maps().size()==expected.size() && setup.mapList.items.size()==expected.size(),"title pack count");
        Check(setup.map && maps.FindMap(setup.map->id)==setup.map,"catalog replaced selection");
        int desolatia=-1;
        for (unsigned i=0;i<maps.Maps().size();++i) {
            const auto& map=maps.Maps()[i];
            Check(expected.erase(map.id)==1 && maps.FindMap(map.id)==&map,"unexpected or duplicate map");
            Check(map.id.compare(0,7,"sc2_d1_")==0?map.pack==4:map.pack>=0 && map.pack<=3,"scenario pack");
            Check(!map.name.empty() && setup.mapList.items[i]==map.name,"map dropdown order");
            if (map.id=="sc2_d1_102") desolatia=int(i);
        }
        Check(expected.empty(),"missing map");
        if (expansion) {
            Check(desolatia>=0 && (std::strcmp(StockGameData::Language(),"us") || desolatia==2),"Desolatia row");
            Pick(setup.mapList,desolatia);
            Check(setup.map==&maps.Maps()[desolatia] && setup.map->id=="sc2_d1_102","Desolatia slot");
        } else {
            Check(!maps.FindMap("sc2_d1_102") && setup.map->pack<=3,"disabled pack removed");
            if (!std::strcmp(StockGameData::Language(),"us"))
                Check(setup.map->id=="sc2_mp_101","base map restored after disabling DLC");
        }
    }
    void PackPreference(bool on) {
        auto value=prefs.Option("DLCEnabled");
        Check(value.Type()==LUA_TBOOLEAN && prefs.ReadBool("profile.profiles.1.options.DLCEnabled",!on)==on &&
              !prefs.HasFile(),"DLC preference on current local profile");
    }
    void MapPacks(unsigned app,int stored,std::initializer_list<bool> states) {
        // Match the launcher's first-run profile initialization in memory.
        // Recreate the title VM between cases while retaining this preference.
        if (stored<0) {
            EnsureUserProfile(L,"Default");
            Script(R"lua(
                local prefs=import('/lua/user/prefs.lua')
                local options=prefs.GetFromCurrentProfile('options') or {}
                options.primary_adapter='windowed'
                prefs.SetToCurrentProfile('options',options)
            )lua");
            Check(LuaIsNil(prefs.Option("DLCEnabled")),"unexpected initial DLC preference");
        } else PackPreference(stored!=0);
        Check(prefs.ReadInt("profile.current",0)==1 &&
              prefs.ReadString("profile.profiles.1.options.primary_adapter","")=="windowed","local title profile");
        auto packs=SteamMapPacks::Query([app](unsigned id) { return id==app; });
        frontend.host.dlcAvailable=packs.Available();
        frontend.setupHost.hasMapPack=[packs](int n) { return packs.Contains(n); };
        Check(frontend.Initialize() && !prefs.HasFile(),"local DLC menu");
        auto* group=main.menu->Find("g_DLC");
        auto* button=main.menu->Find("b_DLC");
        auto* label=main.menu->Find("label_DLC_enable");
        auto* box=main.menu->Find("DLC_checkbox");
        auto* mark=main.menu->Find("DLC_check");
        const bool available=app!=0;
        Check(group && button && label && box && mark && group->visible==available && button->visible==available &&
              box->visible==available && label->visible==available,"installed switch visibility");
        // pc_main_menu.win.bdf anchors g_main to the right edge and vertical center.
        const auto& r=button->rect;
        Check(r.x0==ui.host.width-257 && r.x1==ui.host.width-24 &&
              r.y0==ui.host.height/2+117 && r.y1==ui.host.height/2+165,"PC DLC hit rectangle");
        Check(label->style.localize && label->style.wrap && label->style.font=="pc_button_font_3" &&
              label->style.text.find("<LOC DLC_enable>")==0,"authored DLC label");
        auto caption=LOC_Fallback(LOC(L,label->style.text.c_str()));
        Check(!caption.empty() && caption.find("<LOC ")==std::string::npos,"DLC label localization");
        auto hit=[&](ui::Element* e) {
            return ui::PickSceneControl(display.scenes,(e->rect.x0+e->rect.x1)/2,(e->rect.y0+e->rect.y1)/2,false);
        };
        Check((hit(box)==button)==available && (hit(label)==button)==available,"DLC hit routing");
        auto state=[&](bool on) {
            Check(frontend.front.dlcEnabled==on && mark->visible==on,"active DLC checkmark");
        };
        state(available && stored>0);
        for (bool on:states) {
            if (frontend.front.dlcEnabled!=on) {
                Check(available && hit(box)==button,"DLC switch unavailable");
                MauiEvent event;
                event.x=float((box->rect.x0+box->rect.x1)/2);
                event.y=float((box->rect.y0+box->rect.y1)/2);
                event.keyCode=1;
                event.type=MET_ButtonPress;
                frontend.Dispatch(*button,event);
                state(on);
                PackPreference(on);
                if (!on) Script("assert(__active_mods==nil)");
                event.type=MET_ButtonRelease;
                frontend.Dispatch(*button,event);
                Update();
            }
            state(on);
            PackPreference(available?on:stored>0);
            Script("assert(not __active_mods or table.getn(__active_mods)==0)");
            Enter();
            if (on) Script(R"lua(
                assert(table.getn(__active_mods)==1)
                local mod=__active_mods[1]
                assert(mod.uid=='33AAE20A-5851-13DB-BABE-BCC324D55691' and not mod.ui_only)
            )lua");
            else Script("assert(not __active_mods or table.getn(__active_mods)==0)");
            PackRows(on && (app==40135 || app==40125));
            std::printf("menu packs app %u stored %d on %d maps %zu\n",app,stored,int(on),maps.Maps().size());
            Click(setup.menu,"btn_back");
            Check(main.active && !setup.active && !launches.Pending(),"catalog back to title");
            state(on);
        }
        frontend.Shutdown();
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
    void Exclusions() {
        auto& panel=frontend.exclusions;
        auto read=[&](bool air) {
            auto* manager=frontend.front.sessions->Current();
            GSMGameData game;
            Check(manager && manager->ReadGame(game),"exclusions session");
            Check(game.mOptions.size()==unsigned(air) && game.mOptions.count("AIR")==unsigned(air),
                  "saved exclusions");
        };
        auto show=[&](bool air) {
            Click(setup.menu,"btn_exclusions");
            Check(panel.active && panel.count==14 && panel.menu && panel.menu->visible,"open exclusions");
            for (int i=1;i<=14;++i) {
                auto* box=panel.menu->Find(("exc_"+std::to_string(i)+"_check").c_str());
                Check(box && box->visible==(air && i==2),"exclusions checkmarks");
            }
        };
        auto bound=ui.actions.Size();
        read(false);
        show(false);
        const char* keys[]={"EXPERIMENTALS","AIR","LAND","NAVAL","NUKE","SHIELDS","INTEL",
                            "ADDONS","ALL_RESEARCH_UNITS","ALL_RESEARCH","SLOW_RESEARCH",
                            "MASSCONVERT","NO_DLC","ARTILLERY"};
        int row=0;
        for (auto* key:keys) {
            auto name="exc_"+std::to_string(++row);
            Click(panel.menu,name.c_str());
            auto* box=panel.menu->Find((name+"_check").c_str());
            Check(panel.game.mOptions.size()==1 && panel.game.mOptions.count(key) && box->visible,
                  "exclusion action argument");
            Click(panel.menu,name.c_str());
            Check(panel.game.mOptions.empty() && !box->visible,"clear exclusion action");
        }
        Click(panel.menu,"exc_2");
        Check(panel.game.mOptions.count("AIR") && panel.menu->Find("exc_2_check")->visible,"No Air draft");
        read(false);
        Click(panel.menu,"b_2_2");
        Check(!panel.active && !panel.menu->visible && setup.active && ui.actions.Size()==bound,
              "cancel exclusions");
        read(false);
        show(false);
        Click(panel.menu,"exc_2");
        Click(panel.menu,"b_1_2");
        Check(!panel.active && !panel.menu->visible && setup.active && ui.actions.Size()==bound,
              "accept exclusions");
        read(true);
        show(true);
        Click(panel.menu,"exc_2");
        Click(panel.menu,"b_2_2");
        read(true);
        std::puts("exclusions rows 14 cancel 0 accept AIR cancel AIR");
    }
    void CustomAI() {
        auto& editor=frontend.customAI;
        frontend.customHost.listFont=&rows;
        frontend.customHost.labelWidth=[](const char*,const char*) { return 48.f; };
        auto open=[&] {
            Click(setup.menu,"p2_empty_bg");
            Check(setup.playerList.Count()==6,"AI choices including Custom");
            Pick(setup.playerList,5);
            Check(editor.open && editor.slot==1 && editor.scene && editor.rows.size()==7,
                  "custom AI display");
        };
        auto choose=[&](int row,int value) {
            auto* arrow=editor.rows.at(row)->button;
            Check(arrow,"AI choice arrow");
            Click(editor.scene,arrow->name.c_str());
            Check(editor.dropdown->visible && frontend.List(*editor.dropdown)==&editor.list,"AI options");
            Pick(editor.list,value);
            Check(!editor.dropdown->visible && !arrow->checked,"close AI dropdown");
        };
        auto bound=ui.actions.Size();
        open();
        choose(0,1);
        Click(editor.scene,"b_cancel");
        GSMPlayerData player;
        Check(!editor.open && !setup.ReadPlayer(1,player) && editor.rows.empty() &&
              ui.actions.Size()==bound,"cancel Custom before adding AI");
        open();
        choose(0,2);
        choose(1,2);
        auto& speed=*editor.rows.at(2);
        Check(speed.right && speed.value->style.text=="50%","hard build bonus");
        Click(editor.scene,speed.right->name.c_str());
        Check(speed.value->style.text=="51%","custom build bonus");
        Click(editor.scene,"b_accept");
        Check(!editor.open && setup.ReadPlayer(1,player) && !player.mUnknown2A &&
              ui.actions.Size()==bound,"accept Custom on open seat");
        std::printf("custom profile %s",player.mDifficulty.c_str());
        for (const auto& kv:player.mUnknown94) std::printf(" %s=%s",kv.first.c_str(),kv.second.c_str());
        std::puts("");
        Check(player.mDifficulty=="Custom" && player.mUnknown94.size()==7 &&
              player.mUnknown94.at("aiarchetype")=="Balanced" &&
              player.mUnknown94.at("aibuildbonus")=="0.51","saved custom player");
        Click(setup.menu,"p2_name_bg");
        Pick(setup.playerList,5);
        Check(editor.open && editor.rows.at(2)->value->style.text=="51%","reopen edited AI");
        choose(0,0);
        Click(editor.scene,"b_cancel");
        GSMPlayerData same;
        Check(setup.ReadPlayer(1,same) && same.mUnknown10==player.mUnknown10 &&
              same.mUnknown94==player.mUnknown94 && ui.actions.Size()==bound,
              "cancel keeps existing custom player");
    }
    std::unique_ptr<SessionLaunch> Exercise(bool restricted,bool custom) {
        auto baseline=ui.actions.Size();
        Check(frontend.Initialize(),"could not open the stock scenes");
        Check(prefs.ReadInt("profile.current",0)==1 && !prefs.HasFile(),"private profile");
        std::printf("panels %zu %zu\n",main.menu->Layers().size(),setup.menu->Layers().size());
        Enter();
        Check(maps.Maps().size()==26 && setup.options.size()==9,"base map and option catalog");
        ScrollMaps();
        Pick(setup.mapList,1);
        Check(setup.map==&maps.Maps()[1],"map click");
        std::string selected=setup.map->id,path=setup.map->map;
        Click(setup.menu,"btn_back");
        Check(!setup.active && main.active && !frontend.front.sessions->Stored(),"back to main");
        Check(!launches.Pending(),"unexpected launch");
        Enter();
        Check(setup.map->id==selected,"restore map");
        if (custom) CustomAI();
        else {
            Click(setup.menu,"p2_empty_bg");
            Pick(setup.playerList,2);
        }
        auto* manager=frontend.front.sessions->Current();
        Check(manager && manager->PlayerCount()==2,"AI seat");
        GSMGameData snapshot;
        manager->ReadGame(snapshot);
        std::printf("roster %zu ready %d spots %d teams %u\n",snapshot.mPlayers.size(),
                    int(manager->LocalPlayer().mUnknown2D),int(snapshot.mUnknown80),manager->TeamCount());
        Check(snapshot.mPlayers.size()==2 && manager->TeamCount()==2,"opposing teams");
        if (restricted) Exclusions();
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
void Play(SessionLaunch& pending,const char* assets,bool restricted,bool custom) {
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
    if (custom) {
        stockskirmish::Script(sim.mLua,R"lua(
            local b=ArmyBrains[2]
            assert(b.AIType=='Custom' and b.AIArchetype=='Balanced')
            assert(math.abs(b.BuildBonus-.51)<.00001 and math.abs(b.ResBonus-.65)<.00001)
            assert(math.abs(b.VetBonus-.25)<.00001 and b.IntelType=='None' and b.TargetPref=='Strongest')
        )lua");
        std::puts("custom brain Balanced build 51 income 65 veterancy 25 intel None target Strongest");
    }
    for (unsigned side=0;side<2;++side) {
        auto& commander=Actor(sim,side<<20);
        Check(commander.mVariable.mScmResource && commander.BoneCount()>0,"missing commander");
        auto* air=rules->FindUnit(RResId(side?"ucb0002":"uub0002"));
        auto* land=rules->FindUnit(RResId(side?"ucb0001":"uub0001"));
        Check(air && land,"factory blueprints");
        bool canAir=commander.CanBuild(*air),canLand=commander.CanBuild(*land);
        std::printf("factory options side %u air %d land %d\n",side,int(canAir),int(canLand));
        Check(canAir==!restricted && canLand,"commander exclusion capability");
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
void Run(const char* assets,bool restricted,bool custom) {
    Mount files;
    Test test;
    auto pending=test.Exercise(restricted,custom);
    Check(pending->mLocalIndex==0,"local client index");
    Play(*pending,assets,restricted,custom);
}
} // namespace
int main(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        if (argc==3 && !std::strcmp(argv[1],"--game")) {
            StockGameData files(argv[2]);
            // No Steam calls, real profile access, or mission launch.
            CUserPrefs profile;
            Test(&profile).MapPacks(40135,-1,{true,false,true});
            Test(&profile).MapPacks(0,1,{false});
            Test(&profile).MapPacks(40135,1,{true,false});
            Test(&profile).MapPacks(40125,0,{true,false});
            Test(&profile).MapPacks(40136,0,{true});
            return 0;
        }
        bool restricted=argc==3 && !std::strcmp(argv[2],"--exclusions");
        bool custom=argc==3 && !std::strcmp(argv[2],"--custom-ai");
        if (argc!=2 && !restricted && !custom) return 2;
        Run(argv[1],restricted,custom);
        return 0;
    }
    catch (const std::exception& e) { std::fprintf(stderr,"stockfrontend: %s\n",e.what());return 1; }
}
