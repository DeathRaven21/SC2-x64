#include "ScriptedDecal.h"
#include "AniLuaInternal.h"
#include "LuaBinder.h"
#include "LuaVectors.h"
#include "STIMap.h"
#include <algorithm>

namespace Moho {
namespace {
struct ScriptedDecalTypeInfo final : gpg::RType {
    ScriptedDecalTypeInfo() {
        gpg::RTYPE_Register(&typeid(ScriptedDecal),this,".?AVScriptedDecal@Moho@@");
    }
    void Init() override {                                                    // 0xa75ed0
        mSize=sizeof(ScriptedDecal);
        auto* base=gpg::RTYPE_Of<CScriptObject>();
        AddBase({base->GetName(),base,0});
        Finish();
    }
    const char* GetName() const override { return "ScriptedDecal"; }            // 0xa75ef0
};
char key;
ScriptedDecalLua* Session(lua_State* L) {
    lua_pushlightuserdata(L,&key);
    lua_rawget(L,LUA_REGISTRYINDEX);
    auto* owner=static_cast<ScriptedDecalLua*>(lua_touserdata(L,-1));
    lua_pop(L,1);
    return owner;
}
int Create(lua_State* L) {                                                   // 0xa76020
    if (auto* host=Session(L)) host->Create(LuaObject(L,1)).Table().PushArgument(L);
    else lua_pushnil(L);
    return 1;
}
ScriptedDecal* Decal(lua_State* L) { return ani_lua::Require<ScriptedDecal>(L); }
int Texture(lua_State* L) {                                                  // 0xa76160
    // This executable converts argument two and discards it. The separate
    // SetTexture member is a single ret, with no terrain submission.
    Decal(L)->SetTexture(lua_tostring(L,2));
    return 0;
}
int Scale(lua_State* L) {
    Decal(L)->SetScale(SCR_ReadVector3(LuaObject(L,2)));
    return 0;
}
int ByScreen(lua_State* L) {
    Decal(L)->SetPositionByScreen(SCR_ReadVector2(LuaObject(L,2)));
    return 0;
}
int Position(lua_State* L) {
    Decal(L)->SetPosition(SCR_ReadVector3(LuaObject(L,2)));
    return 0;
}
int Kill(lua_State* L) {
    auto* object=Decal(L);
    if (auto* owner=Session(L)) owner->Destroy(object);
    return 0;
}
using ani_lua::Invoke;
const LuaBinding create{"_c_CreateDecal","Create a decal in the user layer",Invoke<Create>};
const LuaBinding methods[]{
    {"SetTexture","Set the texture and add it to the decal manager",Invoke<Texture>},
    {"SetScale","Scale the text",Invoke<Scale>},
    {"SetPositionByScreen","Set the position based on screen space mouse coords",Invoke<ByScreen>},
    {"SetPosition","Set the position based on wolrd coords",Invoke<Position>},
    {"Destroy","Kill it",Invoke<Kill>}
};
} // namespace

void ScriptedDecal::RegisterReflection() {
    CScriptObject::RegisterReflection();
    static ScriptedDecalTypeInfo type;
}
gpg::RType* ScriptedDecal::GetClass() const { return gpg::RTYPE_Of<ScriptedDecal>(); }
gpg::RRef ScriptedDecal::GetDerivedObjectRef() { return {this,GetClass()}; }

ScriptedDecal::ScriptedDecal(const LuaObject& table,Project camera) : mCamera(std::move(camera)) {
    RegisterReflection();
    if (!Attach(table)) throw LuaRuntimeError("User decal requires a script table");
}
ScriptedDecal::~ScriptedDecal()=default;
void ScriptedDecal::SetPosition(gpg::Vector3 position) {
    if (!HasCoordinates(position)) return;
    mPosition=position;
    mPosition.x-=.5f*mScale.x;
    mPosition.z-=.5f*mScale.z;
}
void ScriptedDecal::SetScale(gpg::Vector3 scale) {
    mScale=scale;
    // Scale passes the old corner as the new center, even on repeated calls.
    SetPosition(mPosition);
}
void ScriptedDecal::SetPositionByScreen(draw::Point2 point) {
    if (!mCamera) throw LuaRuntimeError("User decal requires a WorldCamera");
    SetPosition(mCamera(point));
}

ScriptedDecalLua::ScriptedDecalLua(lua_State* L,ScriptedDecal::Project camera)
    : mState(L),mCamera(std::move(camera)) {
    if (Session(L)) throw LuaRuntimeError("User decals already attached to this state");
    ScriptedDecal::RegisterReflection();
    static LuaMetatableFactory factory;                                       // 0x1577f04
    LuaInitGroups groups;
    CScrLuaClassBinder table(groups.user,"moho.userDecal_methods",factory,"ScriptedDecal");
    CScrLuaBinder constructor(groups.user,create);
    std::vector<std::unique_ptr<CScrLuaBinder>> forms;
    for (auto& fn:methods)
        forms.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,fn,"ScriptedDecal",&factory));
    const int top=lua_gettop(L);
    groups.user.Apply(L);
    lua_settop(L,top);
    lua_pushlightuserdata(L,&key);
    lua_pushlightuserdata(L,this);
    lua_rawset(L,LUA_REGISTRYINDEX);
}
ScriptedDecalLua::~ScriptedDecalLua() {
    lua_pushlightuserdata(mState,&key);
    lua_pushnil(mState);
    lua_rawset(mState,LUA_REGISTRYINDEX);
}
ScriptedDecal& ScriptedDecalLua::Create(const LuaObject& table) {
    mDecals.emplace_back(std::make_unique<ScriptedDecal>(table,mCamera));
    return *mDecals.back();
}
void ScriptedDecalLua::Destroy(ScriptedDecal* object) {
    auto it=std::find_if(mDecals.begin(),mDecals.end(),[&](auto& d){ return d.get()==object; });
    if (it!=mDecals.end()) mDecals.erase(it);
}
} // namespace Moho
