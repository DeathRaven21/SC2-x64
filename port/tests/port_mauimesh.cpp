#include "mauitextures_native.h"
#include "mauimesh_fixture.h"
#include "shape_batch.h"
#include "../src/moho/MauiMesh.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/MeshBlueprint.h"

namespace mauitest {
using namespace Moho;
struct Rules final : RRuleGameRules {
    RMeshBlueprint mesh{"example",this};
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    RMeshBlueprint* FindMesh(const RResId& id) override { return Found(id.mName.c_str())?&mesh:nullptr; }
};
struct Sheet final : ID3DTextureSheet {
    Surface data;
    gpg::Vector3 GetSize() const override { return {float(int(data.width)),float(int(data.height)),0}; }
    U GetOption50() const override { return data.size; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return {}; }
    bool Lock(U& pitch,void*& pixels) override { return data.Lock(pitch,pixels); }
    bool Unlock() override { return data.Unlock(); }
};
struct Resources final : ID3DDeviceResources {
    U sample=0;
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char*,ResourceWatcher*,bool) override { std::abort(); }
    std::shared_ptr<ID3DTextureSheet> CreateTexture(U w,U h,U format,bool alternate) override {
        Check(!alternate);
        auto sheet=std::make_shared<Sheet>();
        return sheet->data.Create(sample,w,h,format)?sheet:nullptr;
    }
};
struct Native : maui64::TextureState {
    Resources resources;
    Rules rules;
    MauiMeshHost host{nullptr,&resources};
    explicit Native(U n) {
        resources.sample=n;
        MAUI_RegisterMeshMethods(vm.Get(),&host);
    }
    CMauiMesh& Mesh() { return dynamic_cast<CMauiMesh&>(*root->mChildren.front()); }
    void Connect() { host.rules=&rules; }
    void Inspect() {
        auto& c=Mesh();
        Check(c.GetDerivedObjectRef().mObj==&c && c.GetClass()->mSize==sizeof(c));
        if (c.mMesh) Check(c.MeshName()=="example");
        const auto q=c.Orientation();
        Trace(c.mMesh,bool(c.mSheet),c.mNeedsRefresh,c.Option150(),q.w,q.x,q.y,q.z);
    }
    void Frame() { Mesh().OnFrame(.125f);Inspect(); }
    void Direct(U n) {
        auto& c=Mesh();
        c.SetOrientation({float(n),-4,.5f,-.25f});
        c.SetOption150(int(n)-10);
        c.Dump();
        Inspect();
    }
    void Draw() {
        shapes::Session batch;
        Mesh().SetAlpha(.25f);
        Mesh().Draw(batch,1);
        batch.Flush();
    }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::Cases<mauitest::Native>(argc,argv); }
