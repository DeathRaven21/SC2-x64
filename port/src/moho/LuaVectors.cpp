#include "LuaVectors.h"
#include "../gpg/FloatMath.h"
#include <array>
#include <cstdint>
extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

namespace Moho {
namespace {
int Component(lua_State* state) {
    if (!lua_istable(state,1)) return luaL_argerror(state,1,"Vector expected");
    const char* key=lua_tostring(state,2);
    if (!key || key[0]<'x' || key[0]>'z' || key[1])
        return luaL_argerror(state,2,"'x', 'y', or 'z' expected");
    return key[0]-'w';
}
int VectorIndex(lua_State* state) {                                           // 0x504540
    lua_rawgeti(state,1,Component(state));
    return 1;
}
int NewIndex(lua_State* state) {                                              // 0x5045d0
    lua_rawseti(state,1,Component(state));
    return 0;
}

struct RestoreTop {
    lua_State* state;
    int top;
    explicit RestoreTop(lua_State* s) : state(s),top(lua_gettop(s)) {}
    ~RestoreTop() { lua_settop(state,top); }
};

constexpr const char* pointKeys[]={"px","py","pz","vx","vy","vz"};
constexpr const char* rectKeys[]={"x0","y0","x1","y1"};

// The point and rectangle formats are ordinary hash tables. Only the
// indexed vectors use the per-state shared metatable.
template<int N>
LuaObject Make(lua_State* state,const float (&values)[N],const char* const* keys=nullptr) {
    RestoreTop restore(state);
    lua_createtable(state,keys ? 0 : N,keys ? N : 0);
    for (int i=0;i<N;++i) {
        if (keys) lua_pushstring(state,keys[i]);
        lua_pushnumber(state,gpg::LoadX87(values[i]));                           // 0x50df00, 0x50df20
        if (keys) lua_rawset(state,-3);
        else lua_rawseti(state,-2,i+1);
    }
    if (!keys) {
        auto meta=LuaVectorFactory().Get(state);
        if (!meta.PushArgument(state).IsPresent() || !lua_istable(state,-1))
            throw LuaRuntimeError("invalid vector metatable");
        lua_setmetatable(state,-2);
    }
    return LuaObject(state,-1);
}

template<int N>
std::array<float,N> Read(const LuaObject& table,const char* const* keys=nullptr) {
    auto* state=table.State();
    if (!state) throw LuaRuntimeError("missing vector state");
    RestoreTop restore(state);
    if (!table.Push() || !lua_istable(state,-1))
        throw LuaRuntimeError("Attempt to index non-table value: \n");
    std::array<float,N> result;
    for (int i=0;i<N;++i) {
        if (keys) {
            lua_pushstring(state,keys[i]);
            lua_rawget(state,-2);
        } else lua_rawgeti(state,-1,i+1);
        result[i]=gpg::LoadX87(lua_tonumber(state,-1));
        lua_pop(state,1);
    }
    return result;
}

// CRT 0xf07940 returns the low word of the truncated x87 int64. The
// indefinite integer for a non-finite or overflowing result has low word 0.
int Truncate(float x) {
    return x>=-0x1p63f && x<0x1p63f ? int32_t(uint32_t(int64_t(x))) : 0;
}

int Vector2(lua_State* state) {                                               // 0x504b90, 0x504c00
    LuaStack args(state);
    draw::Point2 v{args[1].ToNumber(),args[2].ToNumber()};
    SCR_VectorObject(state,v).PushArgument(state);
    return 1;
}
int Vector(lua_State* state) {                                                // 0x504f30, 0x504fa0
    LuaStack args(state);
    gpg::Vector3 v{args[1].ToNumber(),args[2].ToNumber(),args[3].ToNumber()};
    SCR_VectorObject(state,v).PushArgument(state);
    return 1;
}
int MakePointVector(lua_State* state) {                                       // 0x5054a0, 0x505510
    LuaStack args(state);
    PointVector v{{args[1].ToNumber(),args[2].ToNumber(),args[3].ToNumber()},
                  {args[4].ToNumber(),args[5].ToNumber(),args[6].ToNumber()}};
    SCR_PointVectorObject(state,v).PushArgument(state);
    return 1;
}
int Rect(lua_State* state) {                                                  // 0x505c10, 0x505c80
    LuaStack args(state);
    gpg::Rect2f r{args[1].ToNumber(),args[2].ToNumber(),args[3].ToNumber(),args[4].ToNumber()};
    SCR_RectObject(state,r).PushArgument(state);
    return 1;
}
} // namespace

LuaObject CLuaVectorMetatableFactory::Create(lua_State* state) const {
    RestoreTop restore(state);
    lua_newtable(state);
    lua_pushcfunction(state,VectorIndex);
    lua_setfield(state,-2,"__index");
    lua_pushcfunction(state,NewIndex);
    lua_setfield(state,-2,"__newindex");
    return LuaObject(state,-1);
}
const CLuaVectorMetatableFactory& LuaVectorFactory() {
    static const CLuaVectorMetatableFactory factory{LuaSaveSlot::Vector};
    return factory;
}
LuaObject SCR_VectorObject(lua_State* state,draw::Rotation q) {
    return Make(state,{q.x,q.y,q.z,q.w});
}
draw::Rotation SCR_ReadRotation(const LuaObject& table) {
    auto v=Read<4>(table);
    return {v[3],v[0],v[1],v[2]};
}
LuaObject SCR_VectorObject(lua_State* state,draw::Point2 v) {
    return Make(state,{v.x,v.y});
}
draw::Point2 SCR_ReadVector2(const LuaObject& table) {
    auto v=Read<2>(table);
    return {v[0],v[1]};
}
LuaObject SCR_VectorObject(lua_State* state,gpg::Vector3 v) {
    return Make(state,{v.x,v.y,v.z});
}
gpg::Vector3 SCR_ReadVector3(const LuaObject& table) {
    auto v=Read<3>(table);
    return {v[0],v[1],v[2]};
}
PointVector PointVector::Load(const PointVector& v) {
    using gpg::LoadX87;
    return {{LoadX87(v.position.x),LoadX87(v.position.y),LoadX87(v.position.z)},
            {LoadX87(v.velocity.x),LoadX87(v.velocity.y),LoadX87(v.velocity.z)}};
}
LuaObject SCR_PointVectorObject(lua_State* state,const PointVector& p) {
    const auto& a=p.position;
    const auto& b=p.velocity;
    return Make(state,{a.x,a.y,a.z,b.x,b.y,b.z},pointKeys);
}
PointVector SCR_ReadPointVector(const LuaObject& table) {
    auto v=Read<6>(table,pointKeys);
    return {{v[0],v[1],v[2]},{v[3],v[4],v[5]}};
}
LuaObject SCR_RectObject(lua_State* state,gpg::Rect2f r) {
    return Make(state,{r.x0,r.y0,r.x1,r.y1},rectKeys);
}
LuaObject SCR_RectObject(lua_State* state,gpg::Rect2i r) {
    return Make(state,{float(r.x0),float(r.y0),float(r.x1),float(r.y1)},rectKeys);
}
gpg::Rect2f SCR_ReadRect(const LuaObject& table) {
    auto v=Read<4>(table,rectKeys);
    return {v[0],v[1],v[2],v[3]};
}
gpg::Rect2i SCR_ReadRectInt(const LuaObject& table) {
    auto r=SCR_ReadRect(table);
    return {Truncate(r.x0),Truncate(r.y0),Truncate(r.x1),Truncate(r.y1)};
}

const LuaBinding LuaVectorBindings[4]={
    {"Vector2","Create a vector (x,y)",Vector2},                               // 0x504ba0
    {"Vector","Create a vector (x,y,z)",Vector},                               // 0x504f40
    {"PointVector","Create a point vector(px,py,pz, vx,vy,vz)",MakePointVector}, // 0x5054b0
    {"Rect","Create a 2d Rectangle (x0,y0,x1,y1)",Rect}                        // 0x505c20
};
void RegisterLuaVectors(lua_State* state) {                                    // 0x1066650..0x1066680
    LuaVectorFactory();
    RegisterLuaBindings(state,LuaVectorBindings,4,nullptr);
}
} // namespace Moho
