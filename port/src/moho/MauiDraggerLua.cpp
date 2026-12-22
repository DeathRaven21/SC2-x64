#include "MauiDraggerLua.h"
#include "AniLuaInternal.h"
#include "LuaBinder.h"
#include "LuaDiagnostic.h"
#include "MauiFrame.h"
#include "MauiKeyCode.h"
#include <algorithm>

namespace Moho {
namespace {
struct DraggerTypeInfo final : gpg::RType {
    DraggerTypeInfo() {
        gpg::RTYPE_Register(&typeid(CMauiLuaDragger),this,".?AVCMauiLuaDragger@Moho@@");
    }
    void Init() override {
        mSize=sizeof(CMauiLuaDragger);
        auto* base=gpg::RTYPE_Of<CScriptObject>();
        AddBase({base->GetName(),base,0});
        Finish();
    }
    const char* GetName() const override { return "CMauiLuaDragger"; }
};

void Coordinates(CScriptObject& c,const char* name,float x,float y) {
    auto* L=c.Table().State();
    lua_pushnumber(L,x);
    lua_pushnumber(L,y);
    LuaObject first(L,-2),second(L,-1);
    lua_pop(L,2);
    std::vector<LuaObject> unused;
    c.Call(name,unused,first,second);
}

char key;
MauiDraggerLua* Session(lua_State* L) {
    lua_pushlightuserdata(L,&key);
    lua_rawget(L,LUA_REGISTRYINDEX);
    auto* owner=static_cast<MauiDraggerLua*>(lua_touserdata(L,-1));
    lua_pop(L,1);
    return owner;
}
MauiDraggerLua& Owner(lua_State* L) {
    if (auto* owner=Session(L)) return *owner;
    throw LuaRuntimeError("Dragger owner is no longer active");
}

int DestroyDragger(lua_State* L) {                                            // 0x98d7d0
    Owner(L).Destroy(ani_lua::Require<CMauiLuaDragger>(L,true));
    return 1;
}
int InternalCreateDragger(lua_State* L) {                                     // 0x98d910
    auto& c=Owner(L).Create(LuaObject(L,1));
    c.Table().PushArgument(L);
    return 1;
}
int DragKey(lua_State* L) {
    LuaArgument argument(L,2);
    int value=0;
    if (argument.IsNumber()) value=argument.ToInteger();
    else if (lua_isstring(L,2)) {
        EMauiKeyCode code{};
        LuaSetEnum(L,gpg::REF_Make(&code),argument.ToString());
        value=code;
    }
    switch (value) {
    case MKEY_LBUTTON:return 1;
    case MKEY_RBUTTON:return 3;
    case MKEY_MBUTTON:return 2;
    default:return value;
    }
}
int PostDragger(lua_State* L) {                                               // 0x98da80
    auto* frame=lua_isnoneornil(L,1)?nullptr:RequireScriptObject<CMauiFrame>(L,1);
    const int dragKey=DragKey(L);
    auto* drag=lua_isnoneornil(L,3)?nullptr:RequireScriptObject<CMauiLuaDragger>(L,3);
    auto event=MAUI_MakePointerEvent();
    event.keyCode=dragKey;
    MAUI_SetDragger(frame,drag,&event);
    return 0;
}
using ani_lua::Invoke;
const LuaBinding methods[]{
    {"Destroy","Dragger:Destroy() -- destroy this dragger",Invoke<DestroyDragger>},
    {"InternalCreateDragger","InternalCreateDragger(luaobj) -- for internal use by CreateDragger()",Invoke<InternalCreateDragger>},
    {"PostDragger","PostDragger(originFrame, keycode, dragger)\nMake 'dragger' the active dragger from a particular frame. You can pass nil to cancel the current dragger.",Invoke<PostDragger>}
};
} // namespace

void CMauiLuaDragger::RegisterReflection() {
    CScriptObject::RegisterReflection();
    static DraggerTypeInfo info;
}
gpg::RType* CMauiLuaDragger::GetClass() const { return gpg::RTYPE_Of<CMauiLuaDragger>(); }
gpg::RRef CMauiLuaDragger::GetDerivedObjectRef() { return {this,GetClass()}; }
CMauiLuaDragger::CMauiLuaDragger(const LuaObject& table) {
    RegisterReflection();
    if (!Attach(table)) throw LuaRuntimeError("Dragger requires a script table");
}
CMauiLuaDragger::~CMauiLuaDragger()=default;

void CMauiLuaDragger::OnMove(int x,int y) { Coordinates(*this,"OnMove",float(x),float(y)); }
void CMauiLuaDragger::OnMove(const MauiEvent& e) { Coordinates(*this,"OnMove",e.x,e.y); }
void CMauiLuaDragger::OnRelease(const MauiEvent& e) { Coordinates(*this,"OnRelease",e.x,e.y); }
void CMauiLuaDragger::OnCancel() {
    std::vector<LuaObject> unused;
    Call("OnCancel",unused);
}

MauiDraggerLua::MauiDraggerLua(lua_State* L):mState(L) {
    if (Session(L)) throw LuaRuntimeError("Dragger owner is already active");
    CMauiLuaDragger::RegisterReflection();
    MAUI_RegisterKeyCode();
    static LuaMetatableFactory factory;
    LuaInitGroups groups;
    CScrLuaClassBinder table(groups.user,"moho.dragger_methods",factory,"CMauiLuaDragger");
    CScrLuaBinder destroy(groups.user,methods[0],"CMauiLuaDragger",&factory);
    CScrLuaBinder create(groups.user,methods[1]);
    CScrLuaBinder post(groups.user,methods[2]);
    const int top=lua_gettop(L);
    groups.user.Apply(L);
    lua_settop(L,top);
    lua_pushlightuserdata(L,&key);
    lua_pushlightuserdata(L,this);
    lua_rawset(L,LUA_REGISTRYINDEX);
}
MauiDraggerLua::~MauiDraggerLua() {
    mObjects.clear();
    lua_pushlightuserdata(mState,&key);
    lua_pushnil(mState);
    lua_rawset(mState,LUA_REGISTRYINDEX);
}
CMauiLuaDragger& MauiDraggerLua::Create(const LuaObject& table) {
    mObjects.emplace_back(std::make_unique<CMauiLuaDragger>(table));
    return *mObjects.back();
}
void MauiDraggerLua::Destroy(CMauiLuaDragger* object) {
    auto it=std::find_if(mObjects.begin(),mObjects.end(),[object](auto& p){ return p.get()==object; });
    if (it!=mObjects.end()) mObjects.erase(it);
}
} // namespace Moho
