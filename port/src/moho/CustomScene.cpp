#include "CustomScene.h"
#include "LuaCallObserver.h"
#include "LuaUtility.h"
#include "UIScenePath.h"
#include "UISceneStack.h"

namespace Moho::ui {
CustomSceneHost::CustomSceneHost(SceneActions& table,SceneStack* stack):actions(table) {
    if (stack) {
        load=[stack](const char* alias,const char* path) { return stack->Load(alias,path); };
        remove=[stack](const char* alias) { stack->Remove(alias); };
    }
}

CustomScene::~CustomScene() {
    if (bound) Shutdown();
}

void CustomScene::Load(std::string name) {
    if (scene) Shutdown();
    alias=std::move(name);
    auto path="/ui/scenes/"+alias+SceneWindowSuffix()+".bdf";
    scene=host.load?host.load(alias.c_str(),path.c_str()):nullptr;
    // The Close action is registered even when a scene fails to load.
    host.actions.Bind("Close",[this](Element&,const MauiEvent&,const std::string&) {
        return Close();
    });
    bound=true;
    SetVisible(true);
}

void CustomScene::Shutdown() {
    host.actions.Unbind("Close");
    bound=false;
    scene=nullptr;
    if (host.remove) host.remove(alias.c_str());
}

void CustomScene::SetVisible(bool show) {
    if (scene) host.transitions.SetVisible(*scene,show);
}

bool CustomScene::Close() {
    SetVisible(false);
    if (auto* L=host.game) {
        const int top=lua_gettop(L);
        auto callback=LuaImportedField(L,"/lua/ui/game/gamemain.lua","CloseCustomUIScene");
        if (callback.Push()) {
            lua_pushstring(L,alias.c_str());
            LuaCallback(L,1,0,"CloseCustomUIScene");
        }
        lua_settop(L,top);
    }
    return false;
}

namespace {
int LoadCustomScene(lua_State* L) {                                             // 0xbdf7f0, 0xbdf860
    const char* name=LuaArgument(L,1).ToString();
    if (!name) return 0;
    static_cast<CustomScene*>(LuaBindingContext(L))->Load(name);
    // The original reports one result without pushing a replacement.
    return 1;
}
const LuaBinding load={"UILoadCustomScene","UICustom - Actives a custom scene",LoadCustomScene};
} // namespace

CustomSceneBinding::CustomSceneBinding(LuaInitGroups& groups,CustomScene& scene)
    : CScrLuaBinder(groups.user,load,"<global>",nullptr,&scene) {}
} // namespace Moho::ui
