#include "../src/moho/UIState.h"
#include "../src/moho/UIConsole.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimConsoleCommands.h"
#include "blueprint_types.h"
#include "uistate_fixture.h"
#include <memory>
extern "C" {
#include <lua.h>
}

namespace uistate {
using namespace Moho;
struct Native {
    Console registry;
    SimConsoleContext view;
    UIConsole ui{registry,view};
    std::vector<std::unique_ptr<CConFunc>> cmds;
    ScriptState user,game;
    UIState state{ui,registry,user.Get()};
    LuaInitGroups groups;
    UIStateBindings bindings{groups,state};
    bool accept=false;
    Native() {
        RegisterUIState();
        auto* type=static_cast<gpg::REnumType*>(bptest::Describe<EUIState>());
        Check(type==type->IsEnumType());
        std::printf("%s",type->mPrefix);
        for (auto& entry:type->mEnums) std::printf(" %d=%s",entry.mValue,entry.mName);
        std::puts("");
        for (auto* name:commands)
            cmds.push_back(std::make_unique<CConFunc>(registry,name,"",[](const ConsoleArgs&){}));
        for (auto* form=groups.user.First();form;form=form->Next())
            std::printf("%s %s %s\n",form->Name(),form->Category(),form->Help());
        groups.user.Apply(user.Get());
        state.Register(game.Get());
        for (auto* vm:{&user,&game}) Check(!vm->Run(script,"@fixture"));
        Check(!user.Run("fail=true","@fixture"));
        Check(!state.SetupUI() && !state.IsInputLocked() && !state.OnBeat() && !lua_gettop(user.Get()));
        state.NoteGameOver();
        Check(!user.Run("fail=false","@fixture"));
        state.reset=[this](lua_State* target) {
            Reset(target==game.Get(),ui.state);
            return accept;
        };
    }
    void Begin(Trial t) {
        accept=t.Reset();
        for (auto* vm:{&user,&game}) Check(!vm->Run(t.Begin(),"@fixture") && !lua_gettop(vm->Get()));
    }
    bool BeginUI(Trial t) {
        switch (t.Op()) {
        case 0:return state.SetupUI();
        case 1:return state.StartSplashScreen();
        case 2:return state.StartHostLobbyUI("host",t.Index(),"one","two","three");
        case 3:return state.StartJoinLobbyUI("join","address","name");
        case 4:return state.StartFrontEndUI();
        case 5:return state.StartGameUI(game.Get());
        case 6:Check(!user.Run("assert(select('#',EngineStartSplashScreens())==0)","@fixture"));break;
        case 7:Check(!user.Run("assert(select('#',EngineStartFrontEndUI())==0)","@fixture"));break;
        }
        return true;
    }
    int Current() const { return ui.state; }
    void Notify(Trial t) {
        state.ShowDesyncDialog(t.Speed(),t.Names());
        state.NoteGameSpeedChanged(t.Index(),t.Speed());
        state.NoteGameOver();
        state.OnApplicationResize(t.i%2,t.i*17,t.i*23);
        state.ActivateChat(t.i&8,t.i&16,t.i&32);
    }
    bool Beat() const { return state.OnBeat(); }
    bool Locked() const { return state.IsInputLocked(); }
    void Trace() {
        for (auto* vm:{&user,&game}) {
            Check(!vm->Run("result=result..':'..GetCurrentUIState()","@fixture"));
            auto* L=vm->Get();
            lua_getglobal(L,"result");
            std::printf(" <%s>",lua_tostring(L,-1));
            lua_pop(L,1);
            Check(!lua_gettop(L));
        }
        std::puts("");
    }
};
} // namespace uistate
int main(int argc,char** argv) { return uistate::Cases<uistate::Native>(argc,argv); }
