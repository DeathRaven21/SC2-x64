#include "EconomyOverlay.h"
#include "EconomyOverlaySettings.h"
#include "MauiControlLua.h"
#include "MauiFloatText.h"
#include "MauiFrame.h"
#include "UIManager.h"
#include "UserUnit.h"
extern "C" {
#include <lua.h>
}

namespace Moho::draw {
void EconomyOverlay::AddText(IUIManager& manager,const std::string& text,UserUnit& unit,
                             gpg::Vector3 offset,std::uint32_t color) {
    if (!manager.HasFrames()) return;
    auto* parent=manager.Frame(0);
    if (!parent) return;
    auto* L=manager.State();
    lua_newtable(L);
    LuaObject table(L,-1);
    lua_pop(L,1);
    auto& label=MauiControlLua::Get(L).Create<CMauiFloatText>(table,parent);
    using S=EconomyOverlaySettings;
    auto font=Font(S::point,"Courier New");
    label.SetFont(font);
    label.SetText(text.c_str());
    label.mVelocity={0,S::velocity};
    label.mPosition=unit.mPosition+offset;
    label.mDuration=S::duration;
    label.mXMin=0;
    label.mXMax=5;
    label.mTextColor=color;
    label.mDropShadow=true;
    label.mNeedsFrameUpdate=true;
    label.UpdateBounds();
    label.OnFrame(0);
    labels.Get(&unit)={S::duration,0,&unit,&label};
}
} // namespace Moho::draw
