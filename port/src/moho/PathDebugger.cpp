#include "PathDebugger.h"
#include "AniLuaInternal.h"
#include <algorithm>

namespace Moho {
namespace {
struct PathDebuggerType final : gpg::RType {
    PathDebuggerType() {                                                      // 0x9cd980
        gpg::RTYPE_Register(&typeid(CPathDebugger),this,".?AVCPathDebugger@Moho@@");
    }
    const char* GetName() const override { return "CPathDebugger"; }          // 0x9cda00
    void Init() override {                                                     // 0x9cd9e0
        mSize=sizeof(CPathDebugger);
        auto* base=gpg::RTYPE_Of<CScriptObject>();                             // 0x9ce010
        AddBase({base->GetName(),base,0});
        Finish();
    }
};

LuaMetatableFactory& Methods() {                                              // 0x1577eb4
    static LuaMetatableFactory methods;
    return methods;
}
} // namespace

void CPathDebugger::RegisterReflection() {
    CScriptObject::RegisterReflection();
    static PathDebuggerType type;
}

CPathDebugger::CPathDebugger(const LuaObject& object) {
    RegisterReflection();
    if (!Attach(object)) throw LuaRuntimeError("Expected a path debugger table");
}
gpg::RType* CPathDebugger::GetClass() const { return gpg::RTYPE_Of<CPathDebugger>(); }
gpg::RRef CPathDebugger::GetDerivedObjectRef() { return {this,GetClass()}; }

int PathDebuggerLuaBindings::Create(lua_State* L) {                          // 0x9cdc70
    auto& self=*static_cast<PathDebuggerLuaBindings*>(LuaBindingContext(L));
    auto object=std::make_unique<CPathDebugger>(LuaObject(L,1));
    object->Table().PushArgument(L);
    self.mObjects.push_back(std::move(object));
    return 1;
}

int PathDebuggerLuaBindings::Destroy(lua_State* L) {                         // 0x9cdb30
    auto& self=*static_cast<PathDebuggerLuaBindings*>(LuaBindingContext(L));
    auto* object=RequireScriptObject<CPathDebugger>(L,1);                     // 0x9ce070
    auto& objects=self.mObjects;
    auto it=std::find_if(objects.begin(),objects.end(),
                         [object](const auto& entry) { return entry.get()==object; });
    if (it==objects.end()) throw LuaRuntimeError("Incorrect path debugger owner");
    objects.erase(it);
    return 0;
}

PathDebuggerLuaBindings::PathDebuggerLuaBindings(LuaInitGroups& groups)
    : mClass(groups.user,"moho.PathDebugger_methods",Methods(),"CPathDebugger"),
      mDestroy(groups.user,{"Destroy","Destroy the path debugger",ani_lua::Invoke<Destroy>},
               "CPathDebugger",&Methods(),this),
      mCreate(groups.user,{"_c_CreatePathDebugger","_c_CreatePathDebugger(luaobj,spec)",
              ani_lua::Invoke<Create>},"<global>",nullptr,this) {
    CPathDebugger::RegisterReflection();
}
} // namespace Moho
