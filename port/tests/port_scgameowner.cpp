#include "scgameowner_fixture.h"
#include "../src/moho/SCGameSessionManager.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/UIDialog.h"
extern "C" {
#include <lua.h>
}

namespace scgameowner {
using namespace Moho;
struct Native {
    ScriptState vm;
    std::shared_ptr<SCGameSessionManager> manager;
    Native() { Check(!vm.Run(setup,"@owner")); }
    void Start(U i) {
        Check(!vm.Run(i&16?"compact=true":"compact=false","@test"));
        SCGameSessionHost host;
        host.lua=vm.Get();
        host.ticks=Ticks;
        host.dialogVisible=[] { return visible; };
        host.toggleDialog=Toggle;
        host.dialog=[](const DialogRequest& request) {
            for (auto* text:request.labels) Check(!text);
            for (const auto& action:request.callbacks) Check(!action);
            Check(!request.tutorial);
            Show(request.text,request.waiting,request.pause);
        };
        manager=SCGameSessionManager::Create(host);
        GameSessionManager& base=*manager;
        Check(base.DefaultHook0C()==1 && !manager->Active() && manager->LastTicks()==ticks);
        GSMGameData game;
        game.mUnknown1A0=i%6;
        manager->UpdateGame(game);
    }
    void Stop(U) {
        std::weak_ptr<GameSessionManager> weak=manager;
        manager.reset();
        Check(weak.expired() && !lua_gettop(vm.Get()));
    }
    std::string Options(bool empty) {
        auto* L=vm.Get();
        auto out=empty?manager->EmptyOptions(L):manager->DefaultOptions(L);
        Check(!lua_gettop(L) && out.Push());
        lua_setglobal(L,"probe");
        out.Release();
        Check(!vm.Run(gsmoptions::inspect,"@fixture"));
        lua_getglobal(L,"result");
        std::string result=lua_tostring(L,-1);
        lua_pop(L,1);
        return result;
    }
    bool Less(U a,U b) {
        GSMPlayerData first,second;
        first.mUnknown10=a;
        second.mUnknown10=b;
        return manager->PlayerLess(first,second);
    }
    void Begin() { manager->BeginCountdown(); }
    void ShowLaunching() { manager->ShowLaunching(); }
    void Cancel() { manager->CancelCountdown(); }
    void Dump() { State(manager->Launching(),manager->Countdown()); }
};
} // namespace scgameowner
int main(int argc,char** argv) { return scgameowner::Run<scgameowner::Native>(argc,argv); }
