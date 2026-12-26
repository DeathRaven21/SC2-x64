#pragma once
#include "DrawMath.h"
#include "LuaFactory.h"
#include "gpg/Rect.h"

namespace Moho {

struct CLuaVectorMetatableFactory final : LuaFactory {                         // 0x5046e0
    using LuaFactory::LuaFactory;
    LuaObject Create(lua_State*) const override;                             // 0x504650
};
const CLuaVectorMetatableFactory& LuaVectorFactory();                          // 0x1066630

// Rotation is scalar first in the native representation. Lua tables use
// x,y,z,w, with named access only for the first three components.
LuaObject SCR_VectorObject(lua_State*,draw::Rotation);                         // 0x504700
draw::Rotation SCR_ReadRotation(const LuaObject&);                             // 0x504800
LuaObject SCR_VectorObject(lua_State*,draw::Point2);                           // 0x5049c0
draw::Point2 SCR_ReadVector2(const LuaObject&);                                // 0x504aa0
LuaObject SCR_VectorObject(lua_State*,gpg::Vector3);                           // 0x504cf0
gpg::Vector3 SCR_ReadVector3(const LuaObject&);                                // 0x504de0

struct PointVector {
    gpg::Vector3 position,velocity;
    static PointVector Load(const PointVector&);                             // 0x505470
};
LuaObject SCR_PointVectorObject(lua_State*,const PointVector&);                // 0x5050d0
PointVector SCR_ReadPointVector(const LuaObject&);                             // 0x5051a0
LuaObject SCR_RectObject(lua_State*,gpg::Rect2f);                              // 0x5056e0
LuaObject SCR_RectObject(lua_State*,gpg::Rect2i);                              // 0x505790
gpg::Rect2f SCR_ReadRect(const LuaObject&);                                    // 0x505850
gpg::Rect2i SCR_ReadRectInt(const LuaObject&);                                 // 0x505a30

extern const LuaBinding LuaVectorBindings[4];
void RegisterLuaVectors(lua_State*);

} // namespace Moho
