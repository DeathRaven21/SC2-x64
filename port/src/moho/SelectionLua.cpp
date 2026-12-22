#include "SelectionLua.h"
#include "AniLuaInternal.h"
#include "SelectionPass.h"
#include "UserOrder.h"
#include <cstdint>

namespace Moho::draw {

void AddBlinkyBox(SelectionPass& pass,UserEntity* entity,float onTime,float offTime,float duration) {
    // Every request gets its own weak link and starts in the off phase.
    auto& flash=pass.flashes.emplace_back();
    flash.entity.Set(entity);
    flash.visible=false;
    flash.onTime=onTime;
    flash.offTime=offTime;
    flash.duration=duration;
}

int SelectionLuaBindings::Blink(lua_State* L) {
    auto& context=*static_cast<SelectionLuaBindings*>(LuaBindingContext(L));
    // The original truncates to a signed qword before using the low dword.
    const float value=LuaArgument(L,1).ToNumber();
    unsigned id=value>=-0x1p63f && value<0x1p63f ? unsigned(std::int64_t(value)) : 0;
    auto it=context.orders.entities.find(id);
    if (it!=context.orders.entities.end() && it->second) {
        const float duration=LuaArgument(L,4).ToNumber();
        const float off=LuaArgument(L,3).ToNumber();
        const float on=LuaArgument(L,2).ToNumber();
        AddBlinkyBox(context.pass,it->second,on,off,duration);
    }
    return 0;
}

// Startup 0x1089fd0 forwards to 0xa09410.
SelectionLuaBindings::SelectionLuaBindings(LuaInitGroups& groups,UserOrderContext& client,
                                           SelectionPass& selection)
    : orders(client),pass(selection),
      binding(groups.user,{"AddBlinkyBox","AddBlinkyBox(entityId, onTime, offTime, totalTime)",
                           ani_lua::Invoke<Blink>},"<global>",nullptr,this) {} // 0xa09400
} // namespace Moho::draw
