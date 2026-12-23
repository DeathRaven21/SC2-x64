#pragma once
#include "stock_skirmish_native.h"
#include "../src/moho/FrontendSkirmish.h"
#include "../src/moho/CommandLine.h"
#include "../src/moho/DiskBdf.h"
#include "../src/moho/DoScript.h"
#include "../src/moho/LanguageSettings.h"
#include "../src/moho/Localization.h"
#include "../src/moho/LuaGameLibraries.h"
#include "../src/moho/LuaTransfer.h"
#include "../src/moho/SessionExit.h"
#include "../src/moho/SessionLaunch.h"
#include "../src/moho/UISceneConsole.h"
#include "../src/moho/UIScenePath.h"
#include "../src/moho/UserDumpLua.h"
#include "../src/moho/UserOptions.h"
#include "../src/moho/UserPrefsLua.h"
#include "../src/moho/VirtualFileSystem.h"
#include <cstdio>
#include <stdexcept>
extern "C" {
#include <lua.h>
}


namespace stockfrontend {
using namespace Moho;

// The real frontend and its smoke test use the same Lua state, profile
// bindings and script order. The caller owns the mounted menu archives.
struct Context {
    CommandLine command{0,nullptr};
    // The title can be recreated after a match without discarding the
    // player's preferences. A standalone frontend owns a private profile.
    std::unique_ptr<CUserPrefs> localPrefs;
    CUserPrefs& prefs;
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
    explicit Context(CUserPrefs* profile=nullptr)
        :localPrefs(profile?nullptr:std::make_unique<CUserPrefs>()),
         prefs(profile?*profile:*localPrefs) {
        RegisterGameDataBindings(L);
        RegisterUserPlatform(L);
        LOC_RegisterLua(L);
        RegisterUILanguage(L);
        command.Register(L);
        bindings.Register(L);
        dump.Register(L);
        Script(R"lua(
__diskwatch={}
__language=__language or 'us'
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
            // The normal PC screens pass an empty suffix to 0xb27830.
            // The file index resolves .bdf to the .win.bdf package member.
            auto key=ui::ScenePath(name);
            return DISK_GetFileSystem()->Resolve(key.c_str());
        };
        ui.builtins.play=[](const char*) { return true; };
        ui.builtins.execute=[](const char*) {};
        ui::SceneScriptHost scripts;
        scripts.state=L;
        ui.Initialize(scripts);
    }
};

} // namespace stockfrontend
