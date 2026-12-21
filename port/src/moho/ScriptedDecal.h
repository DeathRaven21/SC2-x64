#pragma once
#include "DebugDraw.h"
#include "ScriptObject.h"
#include <functional>
#include <memory>
#include <vector>

namespace Moho {
class ScriptedDecal final : public CScriptObject {
public:
    using Project=std::function<gpg::Vector3(draw::Point2)>;
    ScriptedDecal(const LuaObject& table,Project);                             // 0xa75bc0
    ~ScriptedDecal() override;
    static void RegisterReflection();
    gpg::RType* GetClass() const override;
    gpg::RRef GetDerivedObjectRef() override;

    void SetPosition(gpg::Vector3);                                          // 0xa75c90
    void SetPositionByScreen(draw::Point2);                                   // 0xa75cf0
    void SetScale(gpg::Vector3);                                             // 0xa75d60
    void SetTexture(const char*) {}                                          // 0xa75dd0
private:
    Project mCamera;                                                         // +0x34 WorldCamera
public:
    gpg::Vector3 mScale{1,1,1};                                              // +0x38
    gpg::Vector3 mPosition{};                                                // +0x44 corner
};

// Own only the user-layer objects made by this Lua state. The simulation's
// CDecalBuffer and its terrain decals have a separate lifetime.
class ScriptedDecalLua {
public:
    ScriptedDecalLua(lua_State*,ScriptedDecal::Project);
    ~ScriptedDecalLua();
    ScriptedDecalLua(const ScriptedDecalLua&)=delete;
    ScriptedDecalLua& operator=(const ScriptedDecalLua&)=delete;
    ScriptedDecal& Create(const LuaObject&);
    void Destroy(ScriptedDecal*);
private:
    lua_State* mState;
    ScriptedDecal::Project mCamera;
    std::vector<std::unique_ptr<ScriptedDecal>> mDecals;
};
} // namespace Moho
