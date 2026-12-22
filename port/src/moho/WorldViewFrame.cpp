#include "WorldViewFrame.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
draw::Point2 WorldViewFrame::ScrollDirection() const {
    constexpr draw::Point2 horizontal{1,0},vertical{0,1};                       // 0x10984e0, 0x1098500
    auto delta=mouse.alternate?direction:draw::Point2{};
    auto add=[&](draw::Point2 p) { delta.x+=p.x;delta.y+=p.y; };
    auto subtract=[&](draw::Point2 p) { delta.x-=p.x;delta.y-=p.y; };
    gpg::Rect2i bounds{};
    if (WorldViewSettings::screenEdgeScrollView && scrollBounds && scrollBounds(bounds) && pointer.read) {
        auto p=pointer.read();
        if (p.x==bounds.x0) add(horizontal);
        if (p.y==bounds.y0) add(vertical);
        if (unsigned(p.x)+1u==unsigned(bounds.x1)) subtract(horizontal);
        if (unsigned(p.y)+1u==unsigned(bounds.y1)) subtract(vertical);
    }
    if (WorldViewSettings::arrowKeysScrollView) {
        if (Down(MKEY_UP)) add(vertical);
        if (Down(MKEY_DOWN)) subtract(vertical);
        if (Down(MKEY_LEFT)) add(horizontal);
        if (Down(MKEY_RIGHT)) subtract(horizontal);
    }
    return delta;
}

void WorldViewFrame::NotifyIcons(CMauiControl& control) const {
    auto* L=control.Table().State();
    lua_pushboolean(L,iconsVisible);
    LuaObject value(L,-1);
    lua_pop(L,1);
    std::vector<LuaObject> result;
    control.Call("OnIconsVisible",result,value);
}
} // namespace Moho
