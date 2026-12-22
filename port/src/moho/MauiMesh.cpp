#include "MauiMesh.h"
#include "D3DDevice.h"
#include "GameRules.h"
#include "MeshBlueprint.h"
#include "PrimBatcher.h"
#include <cstring>

namespace Moho {
namespace {
struct MeshTypeInfo final : gpg::RType {
    MeshTypeInfo() {
        gpg::RTYPE_Register(&typeid(CMauiMesh),this,".?AVCMauiMesh@Moho@@");
    }
    void Init() override {
        mSize=sizeof(CMauiMesh);
        auto* base=gpg::RTYPE_Of<CMauiControl>();
        AddBase({base->GetName(),base,0});
        Finish();
    }
    const char* GetName() const override { return "CMauiMesh"; }
};

std::uint32_t Dimension(float v) {
    // Truncating x87 qword store, low 32 bits passed to CreateTexture.
    return v>=-0x1p63f && v<0x1p63f ? std::uint32_t(std::int64_t(v)) : 0;
}
} // namespace

void CMauiMesh::RegisterReflection() {
    CMauiControl::RegisterReflection();
    static MeshTypeInfo info;
}
gpg::RType* CMauiMesh::GetClass() const { return gpg::RTYPE_Of<CMauiMesh>(); }
gpg::RRef CMauiMesh::GetDerivedObjectRef() { return {this,GetClass()}; }
CMauiMesh::CMauiMesh(const LuaObject& table,CMauiControl* parent,MauiMeshHost* host)
    : CMauiControl(table,parent,"Mesh"),mHost(host) {
    RegisterReflection();
    mNeedsFrameUpdate=true;
}
CMauiMesh::~CMauiMesh()=default;

void CMauiMesh::SetMesh(const char* name) {
    if (!mHost || !mHost->rules) return;
    mMesh=mHost->rules->FindMesh(RResId(name?name:""));
    mNeedsRefresh=true;
}
std::string CMauiMesh::MeshName() const { return mMesh?mMesh->mBlueprintId.c_str():""; }

void CMauiMesh::ClearTexture() {
    if (!mSheet) return;
    std::uint32_t pitch=0;
    void* pixels=nullptr;
    if (!mSheet->Lock(pitch,pixels)) return;
    // This path clears the reported byte count only. It does not rasterize
    // the selected blueprint or apply its orientation to the texture.
    const auto bytes=mSheet->GetOption50();
    if (pixels && bytes) std::memset(pixels,0,bytes);
    mSheet->Unlock();
}

void CMauiMesh::OnFrame(float) {
    bool resized=false;
    if (mSheet) {
        const auto size=mSheet->GetSize();
        if (size.x!=mWidth.Get() || size.y!=mHeight.Get()) {
            mSheet.reset();
            resized=true;
        }
    }
    if (!mSheet) {
        auto* resources=mHost?mHost->resources:nullptr;
        if (!resources) resources=CD3DDevice::Get().GetResources();
        const auto height=Dimension(mHeight.Get()),width=Dimension(mWidth.Get());
        if (resources) mSheet=resources->CreateTexture(width,height,2);
        if (resized) mNeedsRefresh=true;
    }
    if (mNeedsRefresh && mMesh) {
        ClearTexture();
        mNeedsRefresh=false;
    }
}
void CMauiMesh::Draw(PrimitiveBatch& batch,unsigned) {
    const float l=mLeft.Get(),t=mTop.Get(),r=mRight.Get(),b=mBottom.Get();
    if (auto* render=dynamic_cast<PrimBatcher*>(&batch)) render->SetSheet(mSheet);
    batch.DrawQuad({{l,t,0},~0u,{0,0}},{{r,t,0},~0u,{1,0}},
                   {{r,b,0},~0u,{1,1}},{{l,b,0},~0u,{0,1}});
}
} // namespace Moho
