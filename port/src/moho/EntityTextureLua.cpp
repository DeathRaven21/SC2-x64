#include "EntityTextureLua.h"
#include "AniLuaInternal.h"
#include "EntityDisplay.h"
#include "EntityLua.h"
#include "EntitySpatial.h"
#include "TextureScroller.h"
#include <stdexcept>

namespace Moho {
namespace {
using ani_lua::Invoke;

// Material indices use the low word of a truncated signed 64-bit value.
unsigned Material(lua_State* L) {
    float n=LuaArgument(L,2).ToNumber();
    return n>=-0x1p63f && n<0x1p63f ? unsigned(static_cast<long long>(n)):0;
}

template<EScrollType type,EUVRType axis=UVR_None>
int Add(lua_State* L) {                                                        // 0x77cbe0..0x77e2a0
    auto& entity=*Entity::Require(L,1);
    SScroller s;
    s.mIndex=Material(L);
    s.mType=type;
    s.mAxis=axis;
    if constexpr (axis!=UVR_None) {
        // All nine single-axis forms put their only speed in this slot.
        s.mInterval=LuaArgument(L,3).ToNumber();
    } else {
        s.mAxis=EUVRType(LuaArgument(L,3).ToInteger());
        if constexpr (type==SCROLLTYPE_Manual) {
            s.mInterval=LuaArgument(L,4).ToNumber();
        } else if constexpr (type==SCROLLTYPE_MotionDerived) {
            s.mOffset=LuaArgument(L,4).ToNumber();
            s.mScale=LuaArgument(L,5).ToNumber();
        } else {
            s.mValue=LuaArgument(L,4).ToNumber();
            s.mInterval=LuaArgument(L,5).ToNumber();
            s.mOtherValue=LuaArgument(L,6).ToNumber();
            s.mOtherInterval=LuaArgument(L,7).ToNumber();
        }
    }
    SetTextureScroller(entity,s);
    return 0;
}

int Remove(lua_State* L) {                                                    // 0x77e560
    auto& entity=*Entity::Require(L,1);
    auto index=Material(L);
    if (!entity.mSpatial || !entity.mSpatial->scroller) return 1;
    if (index>=0xffffffffu/28) throw std::out_of_range("Invalid texture material index");
    RemoveTextureScroller(entity,index);
    return 1;
}

// The four older methods are empty callbacks even when a controller exists.
int Legacy(lua_State*) { return 0; }

int SetIndex(lua_State* L) {                                                  // 0x77e8f0
    auto& entity=*Entity::Require(L,1);
    entity.mVariable.mUnknown110=LuaArgument(L,2).ToInteger();
    return 1;
}

int SetByName(lua_State* L) {                                                 // 0x77ea60
    auto& entity=*Entity::Require(L,1);
    if (const char* name=LuaArgument(L,2).ToString()) SetEntityTextureSet(entity,name);
    return 1;
}

const LuaBinding methods[]{
    {"AddManualScrollerU","Entity:AddManualScrollerU(int MaterialIndex, int speed)",Invoke<Add<SCROLLTYPE_Manual,UVR_U>>},
    {"AddManualScrollerV","Entity:AddManualScrollerV(int MaterialIndex, int speed)",Invoke<Add<SCROLLTYPE_Manual,UVR_V>>},
    {"AddManualUVRotator","Entity:AddManualUVRotator(int MaterialIndex, int speed)",Invoke<Add<SCROLLTYPE_Manual,UVR_R>>},
    {"AddThreadScrollerU","Entity:AddThreadScrollerU(int MaterialIndex, int speed)",Invoke<Add<SCROLLTYPE_MotionDerived,UVR_U>>},
    {"AddThreadScrollerV","Entity:AddThreadScrollerV(int MaterialIndex, int speed)",Invoke<Add<SCROLLTYPE_MotionDerived,UVR_V>>},
    {"AddThreadUVRotator","Entity:AddThreadUVRotator(int MaterialIndex, int speed)",Invoke<Add<SCROLLTYPE_MotionDerived,UVR_R>>},
    {"AddPingPongScrollerU","Entity:AddPingPongScrollerU(int MaterialIndex, int speed)",Invoke<Add<SCROLLTYPE_PingPong,UVR_U>>},
    {"AddPingPongScrollerV","Entity:AddPingPongScrollerV(int MaterialIndex, int speed)",Invoke<Add<SCROLLTYPE_PingPong,UVR_V>>},
    {"AddPingPongUVRotator","Entity:AddPingPongUVRotator(int MaterialIndex, int speed)",Invoke<Add<SCROLLTYPE_PingPong,UVR_R>>},
    {"AddManualUVRScroller","Entity:AddManualUVRScroller(int MaterialIndex, int UVR, int speed)",Invoke<Add<SCROLLTYPE_Manual>>},
    {"AddThreadUVRScroller","Entity:AddThreadUVRScroller(int MaterialIndex, int UVR, float sideDist, float scrollMult)",Invoke<Add<SCROLLTYPE_MotionDerived>>},
    {"AddPingPongUVRScroller","Entity:AddPingPongUVRScroller(int MaterialIndex, int UVR, float ping, float pingSpeed, float pong, float pongSpeed)",Invoke<Add<SCROLLTYPE_PingPong>>},
    {"RemoveUVRScroller","Entity:RemoveUVRScroller(int MaterialIndex)",Invoke<Remove>},
    {"AddManualScroller","Entity:AddManualScroller(scrollSpeed1, scrollSpeed2)",Invoke<Legacy>},
    {"AddThreadScroller","Entity:AddThreadScroller(sideDist, scrollMult)",Invoke<Legacy>},
    {"AddPingPongScroller","Entity:AddPingPongScroller(ping1, pingSpeed1, pong1, pongSpeed1, ping2, pingSpeed2, pong2, pongSpeed2)",Invoke<Legacy>},
    {"RemoveScroller","Entity:RemoveScroller()",Invoke<Legacy>},
    {"SetTextureSetIndex","Entity:SetTextureSetIndex(int index)",Invoke<SetIndex>},
    {"SetTextureSetByName","Entity:SetTextureSetByname(string name)",Invoke<SetByName>}
};
} // namespace

EntityTextureLuaBindings::EntityTextureLuaBindings(LuaInitGroups& groups) {
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Entity",&EntityMethods()));
}
} // namespace Moho
