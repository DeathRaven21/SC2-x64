#include "MauiTreeWheel.h"
#include "AniLuaInternal.h"
#include "LuaBinder.h"
#include "MauiControlLua.h"
#include <stdexcept>

namespace Moho {
namespace {
struct TreeWheelInfo final : gpg::RType {
    TreeWheelInfo() {                                                          // 0x9af0b0
        gpg::RTYPE_Register(&typeid(CMauiTreeWheel),this,".?AVCMauiTreeWheel@Moho@@");
    }
    void Init() override {                                                     // 0x9af110, 0x9af750
        mSize=sizeof(CMauiTreeWheel);
        auto* base=gpg::RTYPE_Of<CMauiControl>();
        AddBase({base->GetName(),base,0});
        Finish();
    }
    const char* GetName() const override { return "CMauiTreeWheel"; }           // 0x9af130
};

int Create(lua_State* L) {                                                     // 0x9af390
    auto* parent=RequireScriptObject<CMauiControl>(L,2);
    auto& control=MauiControlLua::Get(L).Create<CMauiTreeWheel>(LuaObject(L,1),parent);
    control.OnInit();
    lua_settop(L,1);
    return 1;
}
} // namespace

void CMauiTreeWheel::RegisterReflection() {
    CMauiControl::RegisterReflection();
    static TreeWheelInfo info;
}
gpg::RType* CMauiTreeWheel::GetClass() const { return gpg::RTYPE_Of<CMauiTreeWheel>(); }
gpg::RRef CMauiTreeWheel::GetDerivedObjectRef() { return {this,GetClass()}; }

CMauiTreeWheel::CMauiTreeWheel(const LuaObject& table,CMauiControl* parent)
    : CMauiControl(table,parent,"treewheel") {
    RegisterReflection();
}

void CMauiTreeWheel::ReserveEntries(std::size_t count) {
    if (count>MaxEntries) throw std::length_error("vector<T> too long");      // 0x9af690
    mEntries.reserve(count);
}

void MAUI_RegisterTreeWheelMethods(lua_State* L) {
    CMauiTreeWheel::RegisterReflection();
    static LuaMetatableFactory factory;                                        // 0x1577e8c
    LuaInitGroups groups;
    CScrLuaClassBinder table(groups.user,"moho.treewheel_methods",factory,"CMauiTreeWheel");
    CScrLuaBaseClassSpec base(groups.user,factory,MauiControlLua::Factory(),
                              "CMauiTreeWheel","derived from CMauiControl");
    CScrLuaBinder global(groups.user,{"InternalCreateTreeWheel",
        "TreeWheel:InternalCreateTreeWheel(luaobj,parent)",ani_lua::Invoke<Create>});
    int top=lua_gettop(L);
    groups.user.Apply(L);
    lua_settop(L,top);
}
} // namespace Moho
