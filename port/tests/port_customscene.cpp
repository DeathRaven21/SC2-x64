#include "../src/moho/CustomScene.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/MauiEvent.h"
#include "customscene_fixture.h"
extern "C" {
#include <lua.h>
}

namespace customscene {
using namespace Moho;
struct Native {
    ui::Scene panel;
    ui::SceneActions actions;
    ui::CustomSceneHost host{actions};
    ui::CustomScene scene{host};
    LuaInitGroups groups;
    ui::CustomSceneBinding binding{groups,scene};
    ScriptState vm,game;
    bool loaded=false;
    Native() {
        for (auto* f=groups.user.First();f;f=f->Next())
            std::printf("%s %s %s\n",f->Name(),f->Category(),f->Help());
        groups.user.Apply(vm.Get());
        host.game=game.Get();
        host.load=[this](const char* alias,const char* path) {
            Opened(alias,path);
            return loaded?&panel:nullptr;
        };
        host.remove=Removed;
        host.transitions.show=[](ui::Scene&) { Transition(true); };
        host.transitions.hide=[](ui::Scene&) { Transition(false); };
        Check(!game.Run(script,"@fixture"));
    }
    void Start() {
        Check(!scene.Current() && !game.Run("result=''","@fixture"));
    }
    void Load(Trial t) {
        panel.visible=t.Visible();
        panel.active=t.Active();
        loaded=t.Loaded();
        Check(!vm.Run(t.Calls().c_str(),"@fixture") && !lua_gettop(vm.Get()));
    }
    void SetVisible(bool show) { scene.SetVisible(show); }
    bool Close() {
        ui::Element control;
        MauiEvent event{};
        return actions.Dispatch(control,event,"Close","scene close from an attached action");
    }
    void Inspect() {
        State(scene.Current()!=nullptr,panel.visible,panel.active,scene.Name().c_str(),U(actions.Size()));
    }
    void Stop() {
        scene.Shutdown();
        Check(!actions.Size() && !lua_gettop(game.Get()));
        lua_getglobal(game.Get(),"result");
        std::printf(" game %s",lua_tostring(game.Get(),-1));
        lua_pop(game.Get(),1);
    }
};
} // namespace customscene

int main(int argc,char** argv) {
    return customscene::Run<customscene::Native>(argc,argv);
}
