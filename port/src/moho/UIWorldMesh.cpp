#include "UIWorldMesh.h"
#include "BlueprintType.h"
#include "CommandMarkers.h"
#include "D3DDevice.h"
#include "GameRules.h"
#include "LuaTable.h"
#include "ProjectileBlueprint.h"
#include "ResourceManager.h"
#include "ScmFactory.h"
#include "ScriptColor.h"
#include "ShaderPrograms.h"
#include "UnitBlueprint.h"
#include "UnitStreams.h"
#include <cstring>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
void DescribeWorldMesh(BlueprintType<CUIWorldMesh>& type) {
    auto* base=gpg::RTYPE_Of<CScriptObject>();
    type.AddBase({base->GetName(),base,0});                                   // 0xa6ceb0
}

std::string Text(const LuaObject& object) {
    auto* text=object.PushArgument().ToString();
    std::string value=text ? text : "";
    lua_pop(object.State(),1);
    return value;
}
float Number(const LuaObject& object,float fallback) {
    if (LuaIsNil(object)) return fallback;
    float result=object.PushArgument().ToNumber();
    lua_pop(object.State(),1);
    return result;
}
bool IsProp(const LuaObject& object) {
    if (LuaIsNil(object)) return false;
    bool result=object.PushArgument().ToBoolean();
    lua_pop(object.State(),1);
    return result;
}
} // namespace

CUIWorldMesh::CUIWorldMesh(const LuaObject& table) {                           // 0xa6a3c0
    if (!Attach(table)) throw LuaRuntimeError("Expected a world mesh table");
}
void CUIWorldMesh::RegisterReflection() {
    CScriptObject::RegisterReflection();
    static BlueprintType<CUIWorldMesh> type("CUIWorldMesh",".?AVCUIWorldMesh@Moho@@",DescribeWorldMesh);
}
gpg::RType* CUIWorldMesh::GetClass() const { return gpg::RTYPE_Of<CUIWorldMesh>(); }
gpg::RRef CUIWorldMesh::GetDerivedObjectRef() { return {this,GetClass()}; }

void CUIWorldMesh::SetMesh(const LuaObject& description,const UIWorldMeshContext& host) {
    if (!LuaIsTable(description)) return;
    auto field=[&](const char* name) { return LuaRawField(description,name); };
    float scale=Number(field("UniformScale"),1);
    auto colorField=field("Color");
    unsigned color=LuaIsNil(colorField)?0xffffffffu:SCR_Color(Text(colorField));
    float cutoff=Number(field("LODCutoff"),1000);
    auto& renderer=host.renderer ? *host.renderer : draw::MeshRenderer::Get();
    auto name=field("MeshName");
    if (!LuaIsNil(name)) {
        // ShaderName is required even though 0xa6a9aa always uses the Unit shader.
        if (LuaIsNil(field("ShaderName")) || LuaIsNil(field("TextureName"))) return;
        auto& resources=host.resources ? *host.resources : ResourceManager::Get();
        auto geometry=GetScmResource(resources,Text(name).c_str());
        auto material=std::make_shared<MeshMaterial>();
        auto& device=CD3DDevice::Get();
        auto* textures=host.textures ? host.textures : device.GetResources();
        auto* shaders=host.shaders ? host.shaders : dynamic_cast<ShaderPrograms*>(device.GetShaders());
        if (textures && shaders)
            material->Prepare(draw::CommandMarkers::Material(Text(field("TextureName")),{}),
                              *textures,*shaders);
        instance=renderer.Create(host.tick,color,{scale,scale,scale},false,cutoff,
                                 std::move(geometry),std::move(material));
    } else {
        auto identifier=field("BlueprintID");
        if (LuaIsNil(identifier) || !host.rules) return;
        RResId key;
        key.mName=Text(identifier);
        RMeshBlueprint* mesh=nullptr;
        if (IsProp(field("IsProp"))) {
            auto* prop=host.rules->FindProp(key);
            if (!prop) return;
            mesh=host.rules->FindMesh(prop->mDisplay.mMeshBlueprint);
            scale=prop->mDisplay.mUniformScale;
        } else {
            auto* unit=host.rules->FindUnit(key);
            if (!unit) return;
            mesh=host.rules->FindMesh(unit->mDisplay.mMeshBlueprint);
            scale=unit->mDisplay.mUniformScale;
        }
        auto& resources=host.resources ? *host.resources : ResourceManager::Get();
        instance=renderer.Create(resources,host.tick,color,0xffffffffu,mesh,{scale,scale,scale},false);
    }
    dirty=true;
    complete=instance ? 1.f : 0.f;
    auxiliary=0;
    SetHidden(true);
}

void CUIWorldMesh::SetStance(const VTransform& transform) {
    if (!instance) return;
    auto& model=instance->model;
    const auto& levels=instance->Resource()->Levels();
    if (levels.empty()) return;
    auto& source=levels.front()->geometry;
    if (!source) return;
    auto& motion=model.body->motion;
    if (!motion) motion.emplace();
    motion->SetTransforms(model.tick,transform,transform,*source,model.Scale(),{1,1,1},&instance->entry);
}
void CUIWorldMesh::Sample(unsigned tick,float fraction) {
    if (!instance) return;
    auto& model=instance->model;
    const auto& levels=instance->Resource()->Levels();
    if (levels.empty()) return;
    auto& source=levels.front()->geometry;
    auto& motion=model.body->motion;
    model.tick=tick;
    model.fraction=fraction;
    if (motion && source && motion->Update(tick,fraction,*source,model.Scale(),false)) {
        model.transform=motion->Transform();
        dirty=true;
    }
}
void CUIWorldMesh::SetHidden(bool value) {
    if (instance) instance->model.body->shown=!value;
}
bool CUIWorldMesh::IsHidden() const { return instance && !instance->model.body->shown; }
void CUIWorldMesh::SetFractionHealthParameter(float value) {
    if (instance) instance->model.health=value;
}
void CUIWorldMesh::SetLifetimeParameter(float value) {
    if (instance) instance->model.effect=value;
}
void CUIWorldMesh::SetColor(unsigned value) {
    if (!instance) return;
    auto& body=*instance->model.body;
    body.primaryColor=value;
    body.secondaryColor=0xffffffffu;
}
void CUIWorldMesh::SetScale(const gpg::Vector3& value) {
    if (instance) instance->model.body->axes=value;
}
gpg::Vector3 CUIWorldMesh::GetInterpolatedPosition() const {
    return instance ? instance->model.transform.position : gpg::Vector3{};
}
gpg::Sphere CUIWorldMesh::GetInterpolatedSphere() const {
    if (!instance) return {};
    auto& motion=instance->model.body->motion;
    if (!motion || !motion->Sampled()) return draw::InvalidSphere();
    auto bounds=instance->Bounds();
    return draw::LoadSphere(bounds.box.center,bounds.radius);
}
draw::Box3f CUIWorldMesh::GetInterpolatedOrientedBox() const {
    if (!instance) return {};
    auto& motion=instance->model.body->motion;
    if (!motion || !motion->Sampled()) return draw::InvalidBox();
    return instance->Bounds().box;
}
gpg::AxisAlignedBox CUIWorldMesh::GetInterpolatedAlignedBox() const {           // 0xa69f30
    auto box=GetInterpolatedOrientedBox();
    if (dirty || std::memcmp(&box,&cachedBox,sizeof box)) {
        cachedBox=box;
        aligned=draw::Enclose(box);
        dirty=false;
    }
    return aligned;
}
gpg::Vector4 CUIWorldMesh::GetInterpolatedScroll(unsigned index) const {
    if (!instance) return {};
    auto& model=instance->model;
    return draw::UnitUV(model.manipulators,index,model.fraction);
}
} // namespace Moho
