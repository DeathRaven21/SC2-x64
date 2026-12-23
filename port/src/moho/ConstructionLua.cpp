#include "ConstructionLua.h"
#include "ConstructionInput.h"
#include "GameRules.h"
#include "UnitBlueprint.h"
#include "UserOrder.h"
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {
ConstructionInput* Input(lua_State* L) {
    auto* host=static_cast<ConstructionLuaHost*>(LuaBindingContext(L));
    return host?host->input:nullptr;
}
ConstructionBar& Bar(lua_State* L,ConstructionInput& input) {
    auto& host=*static_cast<ConstructionLuaHost*>(LuaBindingContext(L));
    return host.bar?*host.bar:input.panel.bar;
}

int QueueChanged(lua_State* L) {                                               // 0xbdc130
    if (auto* input=Input(L)) {
        auto& refresh=input->radial.updates.queue;
        if (refresh) refresh();
        else input->RefreshQueue();
    }
    return 0;
}

ConstructionInput* WithArmy(lua_State* L) {
    auto* input=Input(L);
    if (!input) return nullptr;
    auto& client=input->client;
    const auto index=unsigned(client.view.army);
    return index<client.armies.size() && client.armies[index]?input:nullptr;
}

int Pause(lua_State* L) {                                                      // 0xbdc1b0
    if (auto* input=WithArmy(L)) input->panel.TogglePause(input->client);
    return 0;
}
int SetAll(lua_State* L,bool paused) {
    if (auto* input=WithArmy(L))
        if (auto* world=input->radial.updates.world) input->panel.PauseAll(input->client,*world,paused);
    return 0;
}
int PauseAll(lua_State* L) { return SetAll(L,true); }                          // 0xbdc270
int UnpauseAll(lua_State* L) { return SetAll(L,false); }                       // 0xbdc330

int Enabled(lua_State* L) {                                                    // 0xbdc3f0
    auto* input=Input(L);
    lua_pushboolean(L,input && input->panel.active);
    return 1;
}
int ShowKeys(lua_State* L) {                                                   // 0xbdc4b0
    if (auto* input=Input(L))
        if (input->presentation.hotkeys) input->presentation.hotkeys();
    return 0;
}

int SelectTab(lua_State* L) {                                                  // 0xbdc530, 0xbdc5a0
    auto* input=Input(L);
    if (!input || !input->panel.scene) return 0;
    auto& panel=input->panel;
    auto* key=LuaArgument(L,1).ToString();
    if (!key) return 0;
    auto* button=panel.scene->Find((std::string("rb_tab_")+key).c_str());
    if (!button || !button->visible) return 0;
    auto* label=panel.scene->Find((std::string("buildmode_tab")+key).c_str());
    if (!label || !label->visible) return 0;
    // Keep the PC strip's packed index in step with the button's tab kind.
    if (*key>='1' && *key<='3' && !key[1]) Bar(L,*input).PickTab(unsigned(*key-'0'));
    panel.SelectTab(input->client,ConstructionTab(button->userData),input->presentation,
                    input->feedback.device,input->feedback.textures);
    panel.host.radio.Select(*button,true,true);
    return 0;
}

int CurrentTab(lua_State* L) {                                                 // 0xbdc700, 0xbdc770
    auto* input=Input(L);
    auto* scene=input?input->panel.scene:nullptr;
    int selected=-1;
    for (int i=1;scene && i<=3;++i) {
        auto* button=scene->Find(("rb_tab_"+std::to_string(i)).c_str());
        if (button && button->visible && button->checked) { selected=i;break; }
    }
    lua_pushnumber(L,selected);
    return 1;
}

int BuildUnit(lua_State* L) {                                                  // 0xbdc860, 0xbdc8d0
    auto* input=Input(L);
    if (!input || input->panel.host.controller) return 0;
    auto& client=input->client;
    auto builders=input->panel.RefreshBuilders(client);
    client.SetBuilders(builders);
    const char* id=LuaArgument(L,1).ToString();
    if (!id || !client.rules) return 0;
    auto* entity=client.rules->FindEntity(RResId(id));
    int quantity=LuaArgument(L,2).ToInteger();
    if (auto* bp=entity?entity->AsUnit():nullptr)
        input->panel.BuildSlot(client,builders,bp,quantity,Bar(L,*input).Slots(),input->feedback);
    return 0;
}

const LuaBinding bindings[]{
    {"UIConstructionOnQueueChanged",
     "UIConstructionOnQueueChanged - Called when the queue is altered so we can update our interface.",QueueChanged},
    {"UIPauseConstructionUnit",
     "UIPauseConstructionUnit - Called on key bound request to pause the construction units.",Pause},
    {"UIPauseAllConstructionUnits",
     "UIPauseAllConstructionUnits - Called on key bound request to pause all construction units.",PauseAll},
    {"UIUnPauseAllConstructionUnits",
     "UIUnPauseAllConstructionUnits - Called on key bound request to pause all construction units.",UnpauseAll},
    {"UIIsConstructionEnabled",
     "UIIsConstructionEnabled - Indicates if the construction scene is active and units can be built.",Enabled},
    {"UIShowConstructionKeyBindings",
     "UIShowConstructionKeyBindings - Shows the keybindings on the construction menu.",ShowKeys},
    {"UISelectConstructionTab",
     "UISelectConstructionTab - Select the construction tab specified by an index (used for control look-up)",SelectTab},
    {"UIGetSelectedConstructionTabIndex",
     "UIGetSelectedConstructionTabIndex - returns the index to the construction tab that is selected",CurrentTab},
    {"UIBuildUnit",
     "UIBuildUnit - attempts to build the unit blueprint specified with the builders selected.",BuildUnit},
};
} // namespace

ConstructionBindings::ConstructionBindings(LuaInitGroups& groups,ConstructionLuaHost* host)
    : mQueue(groups.user,bindings[0],"<global>",nullptr,host),
      mPause(groups.user,bindings[1],"<global>",nullptr,host),
      mPauseAll(groups.user,bindings[2],"<global>",nullptr,host),
      mUnpauseAll(groups.user,bindings[3],"<global>",nullptr,host),
      mEnabled(groups.user,bindings[4],"<global>",nullptr,host),
      mShowKeys(groups.user,bindings[5],"<global>",nullptr,host),
      mSelect(groups.user,bindings[6],"<global>",nullptr,host),
      mSelected(groups.user,bindings[7],"<global>",nullptr,host),
      mBuild(groups.user,bindings[8],"<global>",nullptr,host) {}
} // namespace Moho::ui
