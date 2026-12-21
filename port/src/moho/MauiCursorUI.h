#pragma once
#include "MauiCursorLua.h"
#include "WorldCursorLua.h"
#include <string>

namespace Moho {
namespace draw { class UnitOverlay; }

// Own this object inside the lifetime of the player's Lua state, the
// viewport and the graphics resources. The cursor is composited last.
class MauiCursorUI {
public:
    MauiCursorUI(ID3DDeviceResources&,draw::UnitOverlay&);
    // A reduced script host can provide a setup chunk returning a function
    // to advance its UI coroutine scheduler. A full host uses its own clock.
    bool Attach(CScriptObject&,UserWorldInput&,UserWorldView&,WorldOrderServices&,
                WorldCursorState&,const char* setup=nullptr,UserOrderContext* orders=nullptr);
    bool Advance(float seconds,bool worldHover=true);
    bool Draw(const draw::Camera&,draw::Point2 pointer);
    CMauiCursor* Current() const { return mLua?mLua->Current():nullptr; }
    WorldCursorLua* View() const { return mWorld.get(); }
    const std::string& Error() const { return mError; }
private:
    draw::UnitOverlay& mHud;
    MauiCursorHost mHost;
    std::unique_ptr<MauiCursorLua> mLua;
    std::unique_ptr<WorldCursorLua> mWorld;
    LuaObject mStep;
    std::string mError;
    bool Error(lua_State*);
};
} // namespace Moho
