#pragma once
#include "stock_frontend_native.h"
#include "stock_play_load.h"
#include "stock_save_session.h"
#include "../src/moho/GameStartup.h"
#include "../src/moho/LuaUtility.h"
#include "../src/moho/RuleScript.h"
#include "../src/moho/WldSessionLua.h"
#include <vector>
#include <cstdio>

namespace stockplay {
// Only the first visit to the frontend consumes the startup switches.
// The UI state keeps Lua bindings to this world until the title is released.
struct PCStartup {
    stockfrontend::Context& ctx;
    Moho::WldSessionLua world{ctx.phase,ctx.launches};
    std::string message;

    explicit PCStartup(stockfrontend::Context& context) : ctx(context) {}

    // Accept a map ID or the canonical scenario file in a mounted archive.
    // The directory of the running player also holds unrelated local files.
    static bool MapName(std::string name) {
        for (auto& c:name) {
            if (c=='\\') c='/';
            if (c>='A' && c<='Z') c=char(c-'A'+'a');
        }
        auto id=name;
        if (name.find('/')!=std::string::npos) {
            if (name.compare(0,6,"/maps/")) return false;
            auto end=name.find('/',6);
            if (end==std::string::npos) return false;
            id=name.substr(6,end-6);
            if (name.substr(end)!="/"+id+"_scenario.lua") return false;
        }
        return !id.empty() && id.size()<=64 &&
               id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_-")==std::string::npos;
    }
    bool Begin(int argc,const char* const* argv,MenuLoad& load,bool dlc=false) {
        using namespace Moho;
        ctx.command=CommandLine(argc,argv);
        std::vector<std::string> arg;
        if (ctx.command.Find("/scenario",1,&arg) || ctx.command.Find("/map",1,&arg)) {
            if (!MapName(arg.front())) {
                message="Choose a map ID or its scenario file under /maps/.";
                return false;
            }
        }
        if (ctx.command.Find("/replay",1)) ctx.Script("FrontEndData=FrontEndData or {}");
        if (!arg.empty() || ctx.command.Find("/perf")) {
            world.Register(ctx.L);
            // 0xa4df60. The title has no world cursor or input device yet.
            ctx.Script("function UseGamepad() return HasCommandLineArg('/usegamepad') end");
        }
        GameStartup app;
        app.game.user=ctx.L;
        app.game.message=[this](const char* title,const char* text) {
            message=text;
            std::fprintf(stderr,"%s %s\n",title,text);
        };
        app.openReplay=[&](const std::string& name) {
            auto replay=std::make_unique<LocalReplay>();
            if (!LocalReplaySlots::Matches(name,dlc) || !replay->Open(name) || !load.CheckReplay(*replay,dlc)) return false;
            load.replay=std::move(replay);
            return true;
        };
        app.openSave=[&](std::string name,bool campaign) {
            using Kind=LocalSaveSlots::Kind;
            name=LocalSaveSlots::Resolve(name,campaign?Kind::Campaign:Kind::Skirmish,dlc);
            if (name.empty()) return false;
            // Read the original launch before leaving the title. A bad
            // header must follow GameStartup's normal failure path.
            try {
                if (campaign)
                    load.prepared=std::make_unique<SavedGameLaunch>(stocksave::detail::ReadSlot(name,ctx.L));
                else if (!load.PrepareSkirmish(name,dlc)) return false;
                if (!load.prepared) return false;
            } catch (const std::exception&) {
                return false;
            }
            load.file=std::move(name);
            return true;
        };
        bool splash=false;
        app.splash=[&]{ splash=true; };
        app.Run(ctx.command);
        if (splash) return false;
        // A direct skirmish skips the lobby that normally supplies the
        // official mod. Apply the same profile choice here. Campaigns,
        // saves and replays keep the mod list from their own launch.
        auto* game=ctx.launches.Pending();
        if (!arg.empty() && game && game->mInfo && game->mInfo->AsNew()) {
            auto& info=*game->mInfo->AsNew();
            auto scenario=LuaDecode(info.mScenarioInfo,ctx.L);
            if (stocksave::detail::Field(scenario,"type")=="skirmish") {
                auto pack=LuaRawField(scenario,"mappack");
                int id=LuaIsNil(pack)?0:stockreplay::detail::Number(scenario,"mappack");
                if (!load.packs.Contains(id) || (id>=4 && !dlc)) {
                    ctx.launches.Take();
                    message="This map needs the installed Infinite War pack enabled on the main menu.";
                    return false;
                }
                if (dlc && load.packs.Available()) {
                    auto query=LuaImportedField(ctx.L,"/lua/system/mods.lua","GetOfficialDLCModForSession");
                    auto mods=CallForResult(query);
                    if (!LuaIsNil(mods)) info.mScenarioMods=LuaEncode(mods);
                }
            }
        }
        // Direct files skip MainMenu initialization. Keep the user's existing
        // private profile, creating the default one only on a first visit.
        if (load.replay || !load.file.empty()) EnsureUserProfile(ctx.L,"Default");
        return ctx.launches.Pending() || load.replay || !load.file.empty();
    }
};
} // namespace stockplay
