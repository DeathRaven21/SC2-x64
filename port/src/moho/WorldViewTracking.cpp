#include "WorldViewTracking.h"
#include "LuaCallObserver.h"
#include "LuaUtility.h"
#include "UIScene.h"

namespace Moho {
WorldViewTracking& WorldViewTracking::Get() {
    static WorldViewTracking listener;
    return listener;
}

void WorldViewTracking::Attach(CameraImpl& camera,lua_State* L) {
    state=L;
    camera.tracking.changes.Subscribe(*this);
}

void WorldViewTracking::SetPanel(ui::Scene* panel) {
    indicator=panel?panel->Find("tracking_bg"):nullptr;
}

void WorldViewTracking::Reset() {
    Unsubscribe();
    state=nullptr;
    indicator=nullptr;
}

void WorldViewTracking::OnEvent(const CameraTrackingEvent& change) {
    if (!state) return;
    struct Stack {
        lua_State* L;
        int top=lua_gettop(L);
        ~Stack() { lua_settop(L,top); }
    } stack{state};
    try {
        auto method=LuaImportedField(state,"/lua/ui/game/tracking.lua","OnTrackUnit");
        if (!method.Push()) return;
        lua_pushstring(state,change.camera.c_str());                            // 0xc2b430
        lua_pushboolean(state,change.tracking);
        if (LuaCallback(state,2,0,"OnTrackUnit")) return;
        if (indicator) indicator->SetVisible(change.tracking);                 // 0xbe4ad0
    } catch (const LuaRuntimeError&) {
        // A failed import or callback leaves the indicator untouched.
    }
}
} // namespace Moho
