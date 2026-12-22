#include "WldUIProvider.h"
#include "AniLuaInternal.h"
#include "BatchFactory.h"
#include "BlueprintType.h"
#include "EntityScript.h"
#include "LuaCallObserver.h"
#include "LuaTable.h"
#include "ResourceManager.h"
#include "ScopedWeakPtr.h"
#include <algorithm>

namespace Moho {
namespace {
LuaMetatableFactory& ProviderFactory() {
    static LuaMetatableFactory factory;                                       // 0x1577ec4
    return factory;
}

void DescribeProvider(BlueprintType<CLuaWldUIProvider>& type) {
    CLuaWldUIProvider sample{LuaObject{}};
    auto* base=gpg::RTYPE_Of<CScriptObject>();
    int offset=int(reinterpret_cast<std::uintptr_t>(static_cast<CScriptObject*>(&sample))-
                   reinterpret_cast<std::uintptr_t>(&sample));
    type.AddBase({base->GetName(),base,offset});                               // 0xa69b40
}

LuaObject Dispatch(CScriptObject& object,const char* method,const float* elapsed=nullptr) {
    ScopedWeakPtr<CScriptObject> alive(&object);
    auto callback=object.Get(method);
    auto* L=callback.State();
    if (!L || !alive.Get()) return {};
    int top=lua_gettop(L);
    LuaObject value;
    if (callback.Push() && lua_toboolean(L,-1) && object.Table().Push()) {
        if (elapsed) {
            lua_pushnumber(L,*elapsed);
            LuaCallback(L,2,0,method);                                         // 0x988c00
        } else if (!LuaCallback(L,1,1,method)) value=LuaObject(L,-1);           // 0xa69ba0
    }
    lua_settop(L,top);
    return value;
}
} // namespace

void CLuaWldUIProvider::RegisterReflection() {
    CScriptObject::RegisterReflection();
    static BlueprintType<CLuaWldUIProvider> type("CLuaWldUIProvider",
        ".?AVCLuaWldUIProvider@Moho@@",DescribeProvider);
}

CLuaWldUIProvider::CLuaWldUIProvider(const LuaObject& table,ResourceFactoryHost* host)
    : resources(host) {
    if (table.State() && !Attach(table)) throw LuaRuntimeError("Expected a provider table");
}
gpg::RType* CLuaWldUIProvider::GetClass() const { return gpg::RTYPE_Of<CLuaWldUIProvider>(); }
gpg::RRef CLuaWldUIProvider::GetDerivedObjectRef() { return {this,GetClass()}; }

void CLuaWldUIProvider::StartLoadingDialog(const std::string& name) {
    CallEntityMethod(*this,"StartLoadingDialog",name.c_str());
}
void CLuaWldUIProvider::UpdateLoadingDialog(float elapsed) {
    Dispatch(*this,"UpdateLoadingDialog",&elapsed);
}
bool CLuaWldUIProvider::StopLoadingDialog() {
    auto result=Dispatch(*this,"StopLoadingDialog");
    if (result.Type()!=LUA_TBOOLEAN) return true;
    bool allowed=result.PushArgument().ToBoolean();
    lua_pop(result.State(),1);
    return allowed;
}
void CLuaWldUIProvider::StartWaitingDialog() { CallEntityMethod(*this,"StartWaitingDialog"); }
void CLuaWldUIProvider::UpdateWaitingDialog(float elapsed) {
    Dispatch(*this,"UpdateWaitingDialog",&elapsed);
}
void CLuaWldUIProvider::StopWaitingDialog() { CallEntityMethod(*this,"StopWaitingDialog"); }

void CLuaWldUIProvider::PrefetchTextures() {
    ScopedWeakPtr<CScriptObject> alive(static_cast<CScriptObject*>(this));
    auto table=Dispatch(*this,"GetPrefetchTextures");
    if (!alive.Get() || !LuaIsTable(table)) return;
    std::vector<std::string> names;
    for (LuaTableIterator it(table);it;++it) {
        auto* path=it.Value().PushArgument().ToString();
        if (path) names.emplace_back(path);
        lua_pop(table.State(),1);
    }
    if (names.empty()) return;
    std::sort(names.begin(),names.end());
    auto& handles=pending.mHandles;
    handles.reserve(names.size());
    auto& manager=resources ? *resources:ResourceManager::Get();
    BATCHTEXTURE_RegisterReflection();
    auto* type=gpg::RTYPE_Of<SBatchTextureData>();
    for (auto& name:names) handles.push_back({manager.Request(name.c_str(),type)});
}
bool CLuaWldUIProvider::TexturesReady() const {
    for (auto& handle:pending.mHandles) if (!handle.IsReady()) return false;
    return true;
}
void CLuaWldUIProvider::CreateGameInterface(bool value) {
    CallEntityMethod(*this,"CreateGameInterface",value);
}
void CLuaWldUIProvider::OnStart() { CallEntityMethod(*this,"OnStart"); }
void CLuaWldUIProvider::DestroyGameInterface() { CallEntityMethod(*this,"DestroyGameInterface"); }
void CLuaWldUIProvider::CreateNewUI() { CallEntityMethod(*this,"CreateNewUI"); }
void CLuaWldUIProvider::PostNewUIInit() { CallEntityMethod(*this,"PostNewUIInit"); }

int WldUIBindings::Create(lua_State* L) {                                      // 0xa69860
    auto& owner=*static_cast<WldUIBindings*>(LuaBindingContext(L));
    auto next=std::make_unique<CLuaWldUIProvider>(LuaObject(L,1),owner.resources);
    next->Table().PushArgument(L);
    owner.current=std::move(next);
    return 1;
}
int WldUIBindings::Destroy(lua_State* L) {                                     // 0xa69a00
    auto& owner=*static_cast<WldUIBindings*>(LuaBindingContext(L));
    auto* provider=RequireScriptObject<CLuaWldUIProvider>(L,1,true);
    if (provider && owner.current.get()==provider) owner.Reset();
    return 0;
}
WldUIBindings::WldUIBindings(LuaInitGroups& groups,ResourceFactoryHost* host)
    : resources(host),
      methods(groups.user,"moho.WldUIProvider_methods",ProviderFactory(),"CLuaWldUIProvider"),
      create(groups.user,{"InternalCreateWldUIProvider",
          "InternalCreateWldUIProvider(luaobj) - create the C++ script object",
          ani_lua::Invoke<Create>},"<global>",nullptr,this),
      destroy(groups.user,{"Destroy","WldUIProvider:Destroy() - destroy the wldUIProvider",
          ani_lua::Invoke<Destroy>},"CLuaWldUIProvider",&ProviderFactory(),this) {
    CLuaWldUIProvider::RegisterReflection();
}
} // namespace Moho
