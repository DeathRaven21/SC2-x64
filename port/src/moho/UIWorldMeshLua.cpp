#include "UIWorldMesh.h"
#include "AniLuaInternal.h"
#include "LuaVectors.h"
#include "ScriptColor.h"
#include <algorithm>

namespace Moho {
namespace {
LuaMetatableFactory& MeshFactory() {
    static LuaMetatableFactory factory;
    return factory;
}

int SetMesh(lua_State* L) {                                                    // 0xa6b120
    if (!lua_istable(L,2)) return 0;
    auto& host=*static_cast<UIWorldMeshBindings*>(LuaBindingContext(L));
    ani_lua::Require<CUIWorldMesh>(L)->SetMesh(LuaObject(L,2),host.context);
    return 0;
}
int SetStance(lua_State* L) {                                                  // 0xa6b2f0
    auto rotation=lua_gettop(L)>=3 ? SCR_ReadRotation(LuaObject(L,3)) : draw::Rotation{1,0,0,0};
    auto position=SCR_ReadVector3(LuaObject(L,2));
    ani_lua::Require<CUIWorldMesh>(L)->SetStance({rotation,position});
    return 0;
}
int SetHidden(lua_State* L) {
    ani_lua::Require<CUIWorldMesh>(L)->SetHidden(LuaArgument(L,2).ToBoolean());
    return 0;
}
int IsHidden(lua_State* L) {
    lua_pushboolean(L,ani_lua::Require<CUIWorldMesh>(L)->IsHidden());
    return 0;                                                                  // 0xa6b806
}
template<void (CUIWorldMesh::*setter)(float)>
int SetParameter(lua_State* L) {
    (ani_lua::Require<CUIWorldMesh>(L)->*setter)(LuaArgument(L,2).ToNumber());
    return 0;
}
int SetColor(lua_State* L) {
    ani_lua::Require<CUIWorldMesh>(L)->SetColor(SCR_Color(LuaObject(L,2)));
    return 0;
}
int SetScale(lua_State* L) {
    ani_lua::Require<CUIWorldMesh>(L)->SetScale(SCR_ReadVector3(LuaObject(L,2)));
    return 0;
}
void Field(lua_State* L,const char* name,float value) {
    lua_pushnumber(L,value);
    lua_setfield(L,-2,name);
}
void Field(lua_State* L,const char* name,gpg::Vector3 value) {
    SCR_VectorObject(L,value).PushArgument(L);
    lua_setfield(L,-2,name);
}
int GetInterpolatedPosition(lua_State* L) {
    auto value=ani_lua::Require<CUIWorldMesh>(L)->GetInterpolatedPosition();
    SCR_VectorObject(L,value).PushArgument(L);
    return 1;
}
int GetInterpolatedSphere(lua_State* L) {
    auto s=ani_lua::Require<CUIWorldMesh>(L)->GetInterpolatedSphere();
    lua_createtable(L,0,2);
    Field(L,"vector",s.center);
    Field(L,"radius",s.radius);
    return 1;
}
int GetInterpolatedAlignedBox(lua_State* L) {
    auto b=ani_lua::Require<CUIWorldMesh>(L)->GetInterpolatedAlignedBox();
    lua_createtable(L,0,6);
    Field(L,"xMin",b.low.x);
    Field(L,"yMin",b.low.y);
    Field(L,"zMin",b.low.z);
    // All three upper limits use the xMax key in the original Lua table.
    Field(L,"xMax",b.high.x);                                                 // 0xa6c78f
    Field(L,"xMax",b.high.y);                                                 // 0xa6c7a5
    Field(L,"xMax",b.high.z);                                                 // 0xa6c7bb
    return 1;
}
int GetInterpolatedOrientedBox(lua_State* L) {
    auto b=ani_lua::Require<CUIWorldMesh>(L)->GetInterpolatedOrientedBox();
    lua_createtable(L,0,7);
    Field(L,"center",b.center);
    Field(L,"xAxis",b.axis[0]);
    Field(L,"yAxis",b.axis[1]);
    Field(L,"zAxis",b.axis[2]);
    Field(L,"xExtent",b.extent.x);
    Field(L,"yExtent",b.extent.y);
    Field(L,"zExtent",b.extent.z);
    return 1;
}
int GetInterpolatedScroll(lua_State* L) {
    auto* p=ani_lua::Require<CUIWorldMesh>(L);
    auto value=p->GetInterpolatedScroll(unsigned(LuaArgument(L,2).ToInteger()));
    SCR_VectorObject(L,draw::Point2{value.x,value.y}).PushArgument(L);
    return 1;
}
} // namespace

int UIWorldMeshBindings::Create(lua_State* L) {
    auto& host=*static_cast<UIWorldMeshBindings*>(LuaBindingContext(L));
    auto next=std::make_unique<CUIWorldMesh>(LuaObject(L,1));
    next->Table().PushArgument(L);
    host.meshes.push_back(std::move(next));
    return 1;
}
int UIWorldMeshBindings::Destroy(lua_State* L) {
    auto& host=*static_cast<UIWorldMeshBindings*>(LuaBindingContext(L));
    auto* object=ani_lua::Require<CUIWorldMesh>(L,true);
    auto it=std::find_if(host.meshes.begin(),host.meshes.end(),
                          [&](auto& mesh) { return mesh.get()==object; });
    if (it!=host.meshes.end()) host.meshes.erase(it);
    return 0;
}
void UIWorldMeshBindings::Sample(unsigned tick,float fraction) {
    context.tick=tick;
    for (auto& mesh:meshes) mesh->Sample(tick,fraction);
}

UIWorldMeshBindings::UIWorldMeshBindings(LuaInitGroups& groups)
    : methods(groups.user,"moho.world_mesh_methods",MeshFactory(),"CUIWorldMesh"),
      create(groups.user,{"InternalCreateWorldMesh",
          "InternalCreateWorldMesh(luaobj) -- for internal use by WorldMesh()",ani_lua::Invoke<Create>},
          "<global>",nullptr,this) {
    CUIWorldMesh::RegisterReflection();
    using Mesh=CUIWorldMesh;
    using namespace ani_lua;
    static constexpr LuaBinding bindings[]={
        {"Destroy","WorldMesh:Destroy() -- destroy this world mesh",Invoke<Destroy>},
        {"SetMesh","WorldMesh:SetMesh(meshDesc)",Invoke<SetMesh>},
        {"SetStance","WorldMesh:SetStance(vector position, [quaternion orientation])",Invoke<SetStance>},
        {"SetHidden","WorldMesh:SetHidden(bool hidden)",Invoke<SetHidden>},
        {"IsHidden","bool WorldMesh:IsHidden()",Invoke<IsHidden>},
        {"SetAuxiliaryParameter","WorldMesh:SetAuxiliaryParameter(float param)",
            Invoke<SetParameter<&Mesh::SetAuxiliaryParameter>>},
        {"SetFractionCompleteParameter","WorldMesh:SetFractionCompleteParameter(float param)",
            Invoke<SetParameter<&Mesh::SetFractionCompleteParameter>>},
        {"SetFractionHealthParameter","WorldMesh:SetFractionHealthParameter(float param)",
            Invoke<SetParameter<&Mesh::SetFractionHealthParameter>>},
        {"SetLifetimeParameter","WorldMesh:SetLifetimeParameter(float param)",
            Invoke<SetParameter<&Mesh::SetLifetimeParameter>>},
        {"SetColor","WorldMesh:SetColor(bool hidden)",Invoke<SetColor>},
        {"SetScale","WorldMesh:SetScale(vector scale)",Invoke<SetScale>},
        {"GetInterpolatedPosition","Vector WorldMesh:GetInterpolatedPosition()",Invoke<GetInterpolatedPosition>},
        {"GetInterpolatedSphere","Vector WorldMesh:GetInterpolatedSphere()",Invoke<GetInterpolatedSphere>},
        {"GetInterpolatedAlignedBox","Vector WorldMesh:GetInterpolatedAlignedBox()",Invoke<GetInterpolatedAlignedBox>},
        {"GetInterpolatedOrientedBox","Vector WorldMesh:GetInterpolatedOrientedBox()",Invoke<GetInterpolatedOrientedBox>},
        {"GetInterpolatedScroll","Vector WorldMesh:GetInterpolatedScroll(materialIndex)",Invoke<GetInterpolatedScroll>}
    };
    for (auto& binding:bindings)
        forms.push_back(std::make_unique<CScrLuaBinder>(groups.user,binding,"CUIWorldMesh",&MeshFactory(),this));
}
} // namespace Moho
