#pragma once
#include "MauiDragger.h"
#include <memory>
#include <vector>

namespace Moho {
class CMauiLuaDragger final : public CScriptObject, public IMauiDragger {
public:
    explicit CMauiLuaDragger(const LuaObject&);                                // 0x98d5f0
    ~CMauiLuaDragger() override;                                              // 0x98d660, 0x98e7f0
    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                     // 0x98d3d0
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x98d3f0

    void OnMove(int x,int y) override;                                         // 0x98d710
    void OnMove(const MauiEvent&) override;                                    // 0x98d6f0
    void OnRelease(const MauiEvent&) override;                                 // 0x98d730
    void OnCancel() override;                                                 // 0x98d750
};

// A dragger can outlive pointer capture. Its table stays attached until
// Destroy or the owning user state releases its remaining objects.
class MauiDraggerLua {
public:
    explicit MauiDraggerLua(lua_State*);
    ~MauiDraggerLua();
    MauiDraggerLua(const MauiDraggerLua&)=delete;
    MauiDraggerLua& operator=(const MauiDraggerLua&)=delete;
    CMauiLuaDragger& Create(const LuaObject&);
    void Destroy(CMauiLuaDragger*);
private:
    lua_State* mState;
    std::vector<std::unique_ptr<CMauiLuaDragger>> mObjects;
};
} // namespace Moho
