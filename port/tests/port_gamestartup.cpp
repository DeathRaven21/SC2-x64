#include "GameStartup.h"
#include "CommandLine.h"
#include "ReplaySession.h"
#include "SavedGameSession.h"
#include "ScriptState.h"
#include "SpecialDirectories.h"
#include "gamestartup_fixture.h"
#include "replaysession_fixture.h"
extern "C" {
#include <lua.h>
}

namespace gamestartup {
using namespace Moho;
struct Directories : UserDirectories {
    bool Documents(std::wstring&) const override { return false; }
    void Create(const std::wstring&) const override { std::abort(); }
};

struct Stream : gpg::Stream {
    std::string bytes=replaysession::Bytes("memory");
    Stream() {
        mReadStart=mReadPos=bytes.data();
        mReadEnd=mReadStart+bytes.size();
    }
};
static std::unique_ptr<gpg::Stream> Open(const char* name,ReplayAccess mode) {
    Check(mode==ReplayAccess::Read);
    Replay(name);
    if (Fail()) return {};
    return std::make_unique<Stream>();
}

struct Native {
    Directories directories;
    SpecialDirectories paths{directories,{},true};
    SessionPhase phase;
    SessionLaunchQueue queue{phase};
    SavedGameSession saves{queue};
    LuaInitGroups groups;
    ReplaySessionBinding replays{groups,queue,Open};
    ScriptState vm;
    lua_State* L=vm.Get();
    GameStartup startup;
    Native() {
        Check(!vm.Run(Script(),"@fixture"));
        paths.option=[&](const std::string& key) {
            Check(key=="DLCEnabled");
            lua_getglobal(L,"option");
            LuaObject value(L,-1);
            lua_pop(L,1);
            return value;
        };
        saves.load=[&](const std::string& path,lua_State* state) {
            Check(state==L);
            Save(path.c_str());
            if (Fail()) throw SaveLoadError("InvalidFormat","InvalidFormat");
            SavedGameLaunch result;
            result.mInfo=std::make_shared<LaunchInfoLoad>();
            if (Manager()) result.mManager.emplace();
            return result;
        };
        saves.scenario=[&](const char* name,const char* path,GameSessionManager* manager,bool prepared) {
            Check(!queue.Pending() && bool(manager)==Manager());
            Scenario(name,path,prepared);
        };
        startup.game={L,Message};
        startup.paths=&paths;
        startup.replays=&replays;
        startup.saves=&saves;
        startup.launches=&queue;
        startup.execute=Execute;
        startup.invite=Invite;
        startup.showDebugger=Debugger;
        startup.ensureUser=User;
        startup.splash=Splash;
    }
    std::string Value(const char* key) {
        lua_getglobal(L,key);
        auto* raw=lua_tostring(L,-1);
        Check(raw);
        std::string value=raw;
        lua_pop(L,1);
        return value;
    }
    void Run(int argc,const char* const* argv) {
        Check(!vm.Run(Setup(),"@fixture"));
        phase.phase=7;
        startup.Run(CommandLine(argc,argv));
        auto current=queue.Take();
        Check((phase.phase==1)==bool(current) && !lua_gettop(L));
        Check(!vm.Run("replay=FrontEndData.replay_filename or ''","@fixture"));
        Trace(bool(current),Value("profile").c_str(),Value("launch").c_str(),Value("replay").c_str());
    }
};
} // namespace gamestartup

int main(int argc,char** argv) { return gamestartup::Run<gamestartup::Native>(argc,argv); }
