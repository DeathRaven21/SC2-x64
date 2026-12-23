#include "GameStartup.h"
#include "CommandLine.h"
#include "Path.h"
#include "ReplaySession.h"
#include "SavedGameSession.h"
#include "SpecialDirectories.h"
#include "UserOptions.h"
#include "gpg/Str.h"
#include <cstdlib>
extern "C" {
#include <lua.h>
}

namespace Moho {
bool GameStartup::StartMap(const char* name,bool perf) const {
    EnsureUserProfile(game.user,"Default");
    return game.StartScenario(GameCommand::MapPath(name).c_str(),perf);
}

void GameStartup::Failure(const char* format,const std::string& path) const {
    if (game.message) {
        auto text=gpg::STR_Printf(format,path.c_str());
        game.message("Ack!",text.c_str());
    }
}

bool GameStartup::Replay(const std::string& path) const {
    auto* L=game.user;
    if (L) {
        lua_getglobal(L,"FrontEndData");
        if (lua_istable(L,-1)) {
            lua_pushliteral(L,"replay_filename");
            lua_pushstring(L,path.c_str());
            lua_rawset(L,-3);
        }
        lua_pop(L,1);
        if (openReplay ? openReplay(path) : replays && replays->Launch(L,path.c_str())) return true;
    }
    Failure("Unable to load game replay from %s",path);
    return false;
}

bool GameStartup::Load(std::string path,bool campaign) const {
    if (openSave && game.user) {
        if (openSave(path,campaign)) return true;
        Failure("Unable to load saved game from %s",path);
        return false;
    }
    bool absolute=PATH_IsAbsolute(path.c_str());
    if (!absolute && paths && game.user) {
        auto extension=paths->SaveExtension(campaign);
        path=paths->SaveGames(game.user)+path+"."+extension;
    }
    std::unique_ptr<SessionLaunch> launch;
    if ((absolute || paths) && game.user && saves && launches) {
        try {
            launch=saves->Read(path,game.user);
        } catch (const std::exception&) {
            // Both load switches have the same message and splash fallback.
        }
    }
    if (!launch) {
        Failure("Unable to load saved game from %s",path);
        return false;
    }
    if (saves->scenario) saves->scenario("scenario",path.c_str(),launch->mManager.get(),!campaign);
    launches->Begin(std::move(launch));
    return true;
}

void GameStartup::Run(const CommandLine& command) const {
    if (command.Find("/debug")) {
        if (showDebugger) showDebugger();
        if (ensureUser) ensureUser();
    }
    if (command.Find("/showlog") && execute) execute("WIN_ShowLogDialog true");
    if (command.Find("/uialtclick") && execute) execute("ui_DebugAltClick");

    std::vector<std::string> arg;
    bool started=false;
    if (command.Find("/scenario",1,&arg) || command.Find("/map",1,&arg))
        started=StartMap(arg.front().c_str(),false);
    else if (command.Find("/replay",1,&arg)) started=Replay(arg.front());
    else if (command.Find("/loadskirmish",1,&arg)) started=Load(arg.front(),false);
    else if (command.Find("/loadcampaign",1,&arg)) started=Load(arg.front(),true);
    else if (command.Find("/perf")) started=StartMap("DEVTEST_Perf",true);
    else if (command.Find("+connect_lobby",1,&arg) && invite)
        invite(std::uint64_t(std::strtoll(arg.front().c_str(),nullptr,10)));
    if (!started && splash) splash();
}
} // namespace Moho
