#include "UIManagerLua.h"
#include "UIEventQueues.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
void CUIManager::FlushEvents(UIEventPump& events) {
    ui::EventQueues pending;
    const auto count=mWindows.size();
    pending.Resize(count);
    for (std::size_t i=0;i<count;++i) {
        auto& list=pending.heads[i];
        pending.InsertHandler(list,0,mWindows[i]->Pop());
        pending.InsertHandler(list,1,mWindows[i]->Pop());
    }
    while (events.Pending()) events.Dispatch();
    for (std::size_t i=0;i<count;++i) {
        auto& list=pending.heads[i];
        mWindows[i]->Push(list[1]);
        mWindows[i]->Push(list[0]);
    }
}

namespace {
int SetCursorShader(lua_State* L) {                                           // 0xa4db70
    const char* name=LuaArgument(L,1).ToString();
    if (auto* m=CUIManager::Current()) m->SetCursorShader(name?name:"");
    return 0;
}
int SetUIControlsAlpha(lua_State* L) {                                        // 0xa4dd00
    const auto value=LuaArgument(L,1).ToNumber();
    if (auto* m=CUIManager::Current()) m->SetControlsAlpha(value);
    return 0;
}
int GetUIControlsAlpha(lua_State* L) {                                        // 0xa4ddc0
    if (auto* m=CUIManager::Current()) lua_pushnumber(L,m->ControlsAlpha());
    else lua_pushnil(L);
    return 1;
}
int FlushEvents(lua_State* L) {                                               // 0xa4de10
    if (auto* m=CUIManager::Current())
        m->FlushEvents(*static_cast<UIEventPump*>(LuaBindingContext(L)));
    return 0;
}
int UseNewUI(lua_State* L) {                                                  // 0xa4e0c0
    auto* m=CUIManager::Current();
    lua_pushboolean(L,m && m->UseNewUI());
    return 1;
}
int UseNewFrontend(lua_State* L) {                                            // 0xa4e180
    auto* m=CUIManager::Current();
    lua_pushboolean(L,m && m->UseNewFrontend());
    return 1;
}
int GetXboxScreenHeight(lua_State*) {                                         // 0xa4e1d0
    // The PC callback returns two results without pushing any values.
    return 2;
}
constexpr LuaBinding bindings[]{
    {"SetCursorShader","SetCursorShader(cursor)",SetCursorShader},
    {"SetUIControlsAlpha","SetUIControlsAlpha(float alpha) -- set the alpha multiplier for 2d UI controls",SetUIControlsAlpha},
    {"GetUIControlsAlpha","float GetUIControlsAlpha() -- get the alpha multiplier for 2d UI controls",GetUIControlsAlpha},
    {"FlushEvents","FlushEvents() -- flush mouse/keyboard events",FlushEvents},
    {"UseNewUI","UseNewUI() -- Returns true if we want to use the new UI system on the PC.  Returns true always on X360",UseNewUI},
    {"UseNewFrontend","UseNewFrontend() -- Returns true if we want to use the new UI frontend system on the PC.  Returns true always on X360",UseNewFrontend},
    {"GetXboxScreenHeight","res,widesceen = GetXboxScreenHeight()",GetXboxScreenHeight},
};
} // namespace
UIManagerBindings::UIManagerBindings(LuaInitGroups& groups,UIEventPump& events) {
    for (auto& entry:bindings)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,entry,"<global>",nullptr,&events));
}
void RegisterUIManagerLua(lua_State* L,UIEventPump& events) {
    RegisterLuaBindings(L,bindings,unsigned(std::size(bindings)),&events);
}
} // namespace Moho