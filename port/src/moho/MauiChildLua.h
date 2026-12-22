#pragma once
#include "AniLuaInternal.h"
#include "LuaBinder.h"
#include "MauiControlLua.h"

namespace Moho::maui_lua {
// The group, histogram and item-list descriptors all have a single direct
// CMauiControl base, with their own native size and Lua metatable.
template<class T> void RegisterChildType(const char* name,const char* descriptor) {
    struct Type final : gpg::RType {
        const char* label;
        Type(const char* n,const char* rtti) : label(n) {
            gpg::RTYPE_Register(&typeid(T),this,rtti);
        }
        void Init() override {
            mSize=sizeof(T);
            auto* base=gpg::RTYPE_Of<CMauiControl>();
            AddBase({base->GetName(),base,0});
            Finish();
        }
        const char* GetName() const override { return label; }
    };
    CMauiControl::RegisterReflection();
    static Type type(name,descriptor);
}

template<class T> int CreateChild(lua_State* L) {
    auto* parent=RequireScriptObject<CMauiControl>(L,2);
    auto& child=MauiControlLua::Get(L).Create<T>(LuaObject(L,1),parent);
    child.OnInit();
    child.Table().PushArgument(L);
    return 1;
}

template<class T> void RegisterChildMethods(lua_State* L,const char* type,const char* path,
                                           const char* create,const char* help,
                                           const LuaBinding* methods=nullptr,std::size_t count=0) {
    T::RegisterReflection();
    static LuaMetatableFactory factory;
    LuaInitGroups groups;
    CScrLuaClassBinder table(groups.user,path,factory,type);
    CScrLuaBaseClassSpec base(groups.user,factory,MauiControlLua::Factory(),
                              type,"derived from CMauiControl");
    CScrLuaBinder ctor(groups.user,{create,help,ani_lua::Invoke<CreateChild<T>>});
    std::vector<std::unique_ptr<CScrLuaBinder>> bindings;
    for (std::size_t i=0;i<count;++i)
        bindings.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,methods[i],type,&factory));
    const int top=lua_gettop(L);
    groups.user.Apply(L);
    lua_settop(L,top);
}
} // namespace Moho::maui_lua
