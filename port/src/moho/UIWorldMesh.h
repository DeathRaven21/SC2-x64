#pragma once
#include "LuaBinder.h"
#include "MeshInstance.h"
#include "ScriptObject.h"
#include <memory>
#include <vector>

namespace Moho {
class RRuleGameRules;
class ShaderPrograms;

struct UIWorldMeshContext {
    RRuleGameRules* rules=nullptr;
    ResourceFactoryHost* resources=nullptr;
    draw::MeshRenderer* renderer=nullptr;
    ID3DDeviceResources* textures=nullptr;
    ShaderPrograms* shaders=nullptr;
    unsigned tick=0;
};

class CUIWorldMesh final : public CScriptObject {
    std::unique_ptr<draw::MeshInstance> instance;                              // x86 +0x34
    float complete=0,auxiliary=0;
    mutable bool dirty=true;
    mutable draw::Box3f cachedBox{};
    mutable gpg::AxisAlignedBox aligned{};
public:
    explicit CUIWorldMesh(const LuaObject& table);
    static void RegisterReflection();
    gpg::RType* GetClass() const override;
    gpg::RRef GetDerivedObjectRef() override;

    void SetMesh(const LuaObject& description,const UIWorldMeshContext&);      // 0xa6a4a0
    void SetStance(const VTransform&);
    void SetHidden(bool);
    bool IsHidden() const;
    void SetAuxiliaryParameter(float value) { if (instance) auxiliary=value; }
    void SetFractionCompleteParameter(float value) { if (instance) complete=value; }
    void SetFractionHealthParameter(float);
    void SetLifetimeParameter(float);
    void SetColor(unsigned);
    void SetScale(const gpg::Vector3&);
    gpg::Vector3 GetInterpolatedPosition() const;
    gpg::Sphere GetInterpolatedSphere() const;
    gpg::AxisAlignedBox GetInterpolatedAlignedBox() const;
    draw::Box3f GetInterpolatedOrientedBox() const;
    gpg::Vector4 GetInterpolatedScroll(unsigned index) const;
    void Sample(unsigned tick,float fraction);
    draw::MeshInstance* Instance() const { return instance.get(); }
    float AuxiliaryParameter() const { return auxiliary; }
    float FractionCompleteParameter() const { return complete; }
};

class UIWorldMeshBindings {
    CScrLuaClassBinder methods;
    CScrLuaBinder create;
    std::vector<std::unique_ptr<CScrLuaBinder>> forms;
    std::vector<std::unique_ptr<CUIWorldMesh>> meshes;
    static int Create(lua_State*);
    static int Destroy(lua_State*);
public:
    UIWorldMeshContext context;
    explicit UIWorldMeshBindings(LuaInitGroups&);
    void Reset() { meshes.clear(); }
    void Sample(unsigned tick,float fraction);
    std::size_t Size() const { return meshes.size(); }
};
} // namespace Moho
