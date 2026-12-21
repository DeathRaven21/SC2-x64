#include "LuaOrientation.h"
#include "BeamGeometry.h"
#include "LuaVectors.h"
#include "Orientation.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
using Rotation=draw::Rotation;

Rotation OrientFromDir(lua_State* L) {                                        // 0x544060
    return draw::OrientFromDir(SCR_ReadVector3(LuaObject(L,1)));
}
Rotation EulerToQuaternion(lua_State* L) {                                    // 0x544200
    LuaStack a(L);
    return draw::ToRotation(VEulers3{a[1].ToNumber(),a[2].ToNumber(),a[3].ToNumber()});
}

template<Rotation (*Interpolate)(const Rotation&,const Rotation&,float)>
Rotation InterpolateQuaternion(lua_State* L) {                                 // 0x5443b0, 0x544610
    float alpha=LuaArgument(L,1).ToNumber();
    auto left=SCR_ReadRotation(LuaObject(L,2));
    auto right=SCR_ReadRotation(LuaObject(L,3));
    return Interpolate(left,right,alpha);
}

template<Rotation (*Fn)(lua_State*)>
int Invoke(lua_State* L) {
    try {
        SCR_VectorObject(L,Fn(L)).PushArgument(L);
        return 1;
    } catch (const LuaRuntimeError& error) {
        lua_pushstring(L,error.what());
    }
    return lua_error(L);
}
} // namespace

const LuaBinding LuaOrientationBindings[4]={
    {"OrientFromDir","quaternion OrientFromDir(vector)",Invoke<OrientFromDir>},
    {"EulerToQuaternion","quaternion EulerToQuaternion(float roll, float pitch, float yaw) - converts euler angles to a quaternion",Invoke<EulerToQuaternion>},
    {"MinLerp","quaternion MinLerp(float alpha, quaternion L, quaternion R) - returns minimal lerp between L and R",Invoke<InterpolateQuaternion<draw::Nlerp>>},
    {"MinSlerp","quaternion MinSlerp(float alpha, quaternion L, quaternion R) - returns minimal slerp between L and R",Invoke<InterpolateQuaternion<draw::Slerp>>}
};
void RegisterLuaOrientation(lua_State* state) {                                // 0x1068050..0x1068080
    RegisterLuaBindings(state,LuaOrientationBindings,4,nullptr);
}
} // namespace Moho
