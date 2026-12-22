#pragma once
#include "MauiControl.h"
#include "D3DResources.h"
#include "DrawMath.h"

namespace Moho {
class RRuleGameRules;
class RMeshBlueprint;

// A view supplies its current rules and may override the device resources.
// The host is borrowed for the lifetime of the script binding and controls.
struct MauiMeshHost {
    RRuleGameRules* rules=nullptr;
    ID3DDeviceResources* resources=nullptr;
};

class CMauiMesh final : public CMauiControl {
public:
    CMauiMesh(const LuaObject&,CMauiControl* parent,MauiMeshHost* host);         // 0x9a85c0
    ~CMauiMesh() override;                                                     // 0x9a8680
    static void RegisterReflection();
    gpg::RType* GetClass() const override;                                     // 0x9a8430
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x9a8450
    void OnFrame(float) override;                                             // 0x9a88d0
    void Draw(PrimitiveBatch&,unsigned) override;                              // 0x9a8b80
    void Dump() override {}                                                   // 0x9a8cd0

    void SetMesh(const char*);                                                // 0x9a8710
    std::string MeshName() const;                                             // 0x9a8790
    void SetOrientation(draw::Rotation q) { mOrientation=q;mNeedsRefresh=true; } // 0x9a87e0
    draw::Rotation Orientation() const { return draw::Rotation::Load(mOrientation); } // 0x9a8830
    void SetOption150(int value) { mOption150=value;mNeedsRefresh=true; }      // 0x9a8860
    int Option150() const { return mOption150; }                               // 0x9a8870

    std::shared_ptr<ID3DTextureSheet> mSheet;                                  // +0x130
    bool mNeedsRefresh=false;                                                 // +0x138
    RMeshBlueprint* mMesh=nullptr;                                            // +0x13c
private:
    void ClearTexture();                                                      // 0x9a8880
    draw::Rotation mOrientation{1,0,0,0};                                      // +0x140
    int mOption150=-1;                                                        // +0x150
    MauiMeshHost* mHost;
};

void MAUI_RegisterMeshMethods(lua_State*,MauiMeshHost* host=nullptr);
} // namespace Moho
