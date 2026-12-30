#pragma once
#include "stock_frontend_native.h"
#include "../src/moho/UIDialogLua.h"
#include "../src/moho/UIDialog.h"
#include "../src/moho/CampaignMenu.h"
#include "../src/moho/LoadingScreen.h"
#include "../src/moho/MoviePlayback.h"
#include "../src/moho/LoadingScreenLua.h"
#include "../src/moho/GSMConnection.h"
#include "../src/moho/FrontendHosting.h"

namespace stockcampaign {
using namespace Moho;
using stockskirmish::Require;

struct Mission {
    const char* id;
    const char* faction;
    const char* commander;
    const char* objective;
    unsigned armies,firstUnits,firstEntities;
    int ready;
    int skipDialogue,skipObjective,skipActive;
};
inline constexpr Mission missions[]{
    {"SC2_CA_U01",   "UEF",       "uul0001","<LOC SCENARIO_0413>",4,25,1974, 1,12,13,32},
    {"SC2_CA_C01",   "Cybran",    "ucl0001","<LOC SCENARIO_0155>",3,36, 277, 1,11,12,31},
    {"SC2_CA_I01",   "Illuminate","uil0001","<LOC SCENARIO_0227>",4, 0,2038,31,41,42,61},
    {"SC2_CA_TUT_01","Tutorial",  "uul0001","<LOC SCENARIO_0499>",4, 1, 189, 1, 0, 0, 0},
};
inline const Mission& Lookup(const std::string& id) {
    for (const auto& entry:missions) if (entry.id==id) return entry;
    throw std::runtime_error("unknown mission");
}

// The menu reads the packaged PC scene. No window, sound device or input driver is created.
struct LaunchHost : stockfrontend::Context {
    UIFrontEnd front;
    FrontendHostingServices services;
    FrontendHosting host{front,services};
    LoadingScreenHost loading{ui,exit,L};
    LoadingScreen screen{loading};
    LuaInitGroups groups;
    LoadingScreenLuaBindings transition{groups,screen};
    MoviePlaybackHost movieHost{ui};
    MoviePlayback movie{movieHost};
    MoviePlaybackLuaBindings movies{groups,movie};
    CampaignHost campaign;
    CampaignMenu catalog{command,campaign};
    DialogHost tips;
    UIDialog dialog{tips};
    UIDialogLua feedback{dialog,{},{},{}};
    ~LaunchHost() {
        if (dialog.Initialized()) dialog.Shutdown();
        if (catalog.initialized) catalog.Shutdown();
    }

    void InitializeTip() {
        tips.load=campaign.load;
        tips.remove=campaign.remove;
        tips.unbind=campaign.unbind;
        tips.raise=[this](auto* panel) { if (panel) ui.stack.Raise(panel); };
        tips.bind=[this](const char* name,DialogAction action) {
            ui.actions.Bind(name,[this,action](auto&,const MauiEvent& event,const auto&) {
                return dialog.Dispatch(action,event);
            });
        };
        dialog.Initialize();
    }

    // Select the named entry from the BDF action table. Hit testing and drawing
    // belong to the separate frontend and scene checks.
    void Click(ui::Scene& scene,const char* command,const char* arg=nullptr) {
        for (auto* item:scene.Layers()) for (const auto& group:item->events)
            for (const auto& action:group.second) {
                if (action.name!=command || (arg && action.argument!=arg)) continue;
                Require(item->enabled,"campaign action disabled");
                MauiEvent event;
                event.keyCode=1;
                event.type=EMauiEventType(group.first);
                event.x=float((item->rect.x0+item->rect.x1)/2);
                event.y=float((item->rect.y0+item->rect.y1)/2);
                Require(ui.actions.Dispatch(*item,event,action.name.c_str(),action.argument.c_str()),"campaign action");
                return;
            }
        throw std::runtime_error(std::string("missing scene action ")+command);
    }
    // The title screen's tutorial button bypasses catalog navigation.
    // Its lazy initialization uses the same host and private profile.
    std::unique_ptr<SessionLaunch> Start(const Mission& mission,bool skip,unsigned previous=0,
                                         void (*fromTitle)(LaunchHost&)=nullptr,int difficulty=2) {
        const std::string id=mission.id;
        groups.core.Apply(L);
        groups.user.Apply(L);
        loading.play=[](const char*,SoundHandle&) {};
        EnsureUserProfile(L,"Player");
        Require(GetUserProfileName(L)=="Player" && !prefs.HasFile(),"private campaign profile");
        services.player.prefs=&prefs;
        services.transport->queue=&launches;
        services.transport->userLua=L;
        services.elapsedTicks=[] { return 73531u; };
        services.create=[this] {
            SCGameSessionHost settings;
            settings.lua=L;
            settings.preferences=&prefs;
            settings.ticks=[] { return 1; };
            auto manager=SCGameSessionManager::Create(settings);
            manager->BindLaunch(*services.transport);
            return manager;
        };
        campaign.lua=L;
        campaign.load=[this](const char* alias,const char* name) { return ui.stack.Load(alias,name); };
        campaign.remove=[this](const char* alias) { ui.stack.Remove(alias); };
        campaign.bind=[this](const char* name,CampaignAction action) {
            ui.actions.Bind(name,[this,action](ui::Element& item,const MauiEvent& event,const std::string& arg) {
                return catalog.Dispatch(action,event,&item,arg);
            });
        };
        campaign.unbind=[this](const char* name) { ui.actions.Unbind(name); };
        if (!fromTitle) {
            catalog.Initialize();
            Require(catalog.operationsPerFaction==6,"campaign catalog");
        }
        campaign.preference=[&](const char* key) { return prefs.Read(key); };
        campaign.preferenceInt=[&](const char* key,int fallback) { return prefs.ReadInt(key,fallback); };
        campaign.game.storePreference=[&](const char* key,const LuaObject& value) { prefs.WriteObject(key,value); };
        campaign.game.elapsedTicks=services.elapsedTicks;
        campaign.currentSession=[this](const GameSessionManager* manager) { return front.sessions->Current()==manager; };
        campaign.game.openSession=[this](const char* name,const char* path) {
            std::printf("opening %s %s\n",name,path);
            bool ok=host.OpenNamed(name,path);
            Require(ok && front.sessions->Current(),"hosting named mission");
            return front.sessions->Current();
        };
        campaign.game.submitGame=[](GameSessionManager& s,const GSMGameData& game,unsigned id) {
            Require(s.SubmitGame(game,id),"submit campaign");
        };
        campaign.game.submitPlayer=[](GameSessionManager& s,const GSMPlayerData& player,unsigned id) {
            Require(s.SubmitPlayer(player,id),"submit player");
        };
        campaign.game.start=[](GameSessionManager& s,bool force) {
            std::string reason;
            if (!s.CanLaunch(reason)) throw std::runtime_error(reason);
            return s.Launch(force);
        };
        if (previous) {
            Require(previous<6 && id.size()==10 && id.back()==char('1'+previous),"operation index");
            // Seed only the victories preceding this operation, using the PC
            // campaign order and the private in-memory profile created above.
            lua_pushstring(L,mission.id);
            lua_setglobal(L,"requestedOperation");
            Script(R"lua(
                local target=requestedOperation
                requestedOperation=nil
                local sequence=import('/lua/ui/campaign/campaignmanager.lua').campaignSequence
                local campaign={}
                local found=false
                for _,faction in ipairs({'UEF','Illuminate','Cybran'}) do
                    campaign[faction]={}
                    for _,op in ipairs(sequence[faction]) do
                        if op==target then found=true break end
                        campaign[faction][op]={allPrimary=true}
                    end
                    if found then break end
                end
                assert(found)
                import('/lua/user/prefs.lua').SetToCurrentProfile('campaign',campaign)
            )lua");
        } else if (id=="SC2_CA_I01" || id=="SC2_CA_C01") {
            // For isolated test use only. A temporary profile records the prerequisite final victories
            // so that the normal PC progression rules enable these buttons.
            Script(R"lua(
                import('/lua/user/prefs.lua').SetToCurrentProfile('campaign', {
                    UEF={SC2_CA_U06={allPrimary=true}},
                    Illuminate={SC2_CA_I06={allPrimary=true}}
                })
            )lua");
        }
        if (fromTitle) fromTitle(*this);
        else {
            catalog.Activate(true);
            Require(catalog.menu && catalog.menu->visible,"campaign scene");
            Click(*catalog.menu,"SelectFaction",mission.faction);
            for (unsigned i=0;i<previous;++i) Click(*catalog.menu,"ButtonSelectNextOp");
            Require(catalog.operation==id,"faction operation");
            auto* title=catalog.menu->Find("t_op_title");
            Require(title && !title->style.text.empty(),"missing operation title");
            // Use the same menu action as the player, including the wrap from Hard to Easy.
            Require(difficulty>=1 && difficulty<=3,"requested difficulty");
            for (int n=0;n<2 && catalog.difficulty!=difficulty;++n)
                Click(*catalog.menu,"CampaignToggleDifficulty");
            Require(catalog.difficulty==difficulty,"menu difficulty");
            if (catalog.skipNIS!=skip) Click(*catalog.menu,"SkipNisToggle");
            Require(catalog.skipNIS==skip,"campaign opening selection");
            Click(*catalog.menu,"StartSelectedCampaignOp");
        }
        Require(catalog.menu && !catalog.menu->visible,"campaign menu still open");
        catalog.Shutdown();
        Require(!prefs.HasFile(),"unexpected disk profile");
        auto launch=launches.Take();
        Require(launch && launch->mInfo && launch->mInfo->AsNew() && launch->mClients,"campaign launch missing");
        Require(launch->mName=="/maps/"+id+"/"+id+".scmap" && launch->mLocalIndex==0,"campaign map and source");
        Require(launch->mInfo->mArmies.size()==mission.armies && launch->mInfo->mCommandSources.size()==1 &&
                launch->mInfo->AsNew()->mTeamInfo.size()==mission.armies,"campaign teams");
        std::printf("queued %s %zu armies %zu sources %zu teams\n",launch->mName.c_str(),launch->mInfo->mArmies.size(),
                    launch->mInfo->mCommandSources.size(),launch->mInfo->AsNew()->mTeamInfo.size());
        InitializeTip();
        movie.Initialize();
        Require(movie.Initialized(),"movie panel");
        Script(R"lua(
            local pref=import('/lua/user/prefs.lua').GetPreference('profile')['LoadingFaction']
            local faction=import('/lua/common/factions.lua').Factions[pref]
            UIShowLoadingScreen((faction and faction.loadingMovie) or '/movies/cybran_load.sfd')
        )lua");
        Require(screen.panel && screen.Visible() && !screen.completed,"loading scene");
        Script("UILoadingAllowPlayerReady(false);UILoadingScreenPushToFront();UILoadingScreenLoadComplete()");
        Require(screen.ready && !screen.enabled && !screen.completed,"campaign loading wait");
        return launch;
    }
};

} // namespace stockcampaign
