#include "mesh_fixture.h"
#include "scm_fixture.h"
#include "../src/moho/EntityMesh.h"
#include "../src/moho/Entity.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/MeshBlueprint.h"
#include "../src/moho/ScmFactory.h"

namespace meshfixture {
using namespace Moho;
std::shared_ptr<RScmResource> assets[4];
struct Driver final : RRuleGameRules, ResourceFactoryHost {
    Sim sim;
    Entity e{&sim};
    RMeshBlueprint mesh{"visual",this},alt{"fallback",this};
    static void Setup() {
        SCM_RegisterReflection();
        for (U i=1;i<=3;++i) {
            scmtest::Generate(i);
            auto& file=scmtest::file;
            assets[i]=RScmResource::Create(paths[i+1],gpg::CopyMemBuffer(file.data(),unsigned(file.size())));
            Check(assets[i]!=nullptr);
        }
    }
    Driver() {
        sim.mRules=this;
        e.mVariable.mUnknown119=false;
        alt.mLODs.resize(3);
        alt.mLODs[1].mMeshName=paths[3];
        alt.mLODs[2].mMeshName=paths[4];
        for (U i=1;i<=3;++i) Check(assets[i].use_count()==1);
    }
    int NextBlueprintOrdinal() override { return 77; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    RMeshBlueprint* FindMesh(const RResId& id) override {
        return id.mName=="visual"?&mesh:nullptr;
    }
    void Register(ResourceFactoryBase&) override {}
    void Unregister(ResourceFactoryBase&) override {}
    std::shared_ptr<void> Get(const char* path, ResourceWatcher* watcher,gpg::RType* type) override {
        Check(!watcher && type==gpg::RTYPE_Of<RScmResource>());
        return assets[Lookup(path)];
    }
    void Unlink() { e.mDirty.Unlink(); }
    static U Index(const std::shared_ptr<RScmResource>& x) {
        for (U i=0;i<=3;++i) if (x==assets[i]) return i;
        std::abort();
    }
    void Apply(const char* id,U source,U n,bool fallback,U mask) {
        mesh.mLODs.resize(n);
        for (U i=0;i<n;++i) mesh.mLODs[i].mMeshName=paths[Name(source,i)];
        e.mUnknown1D8=int(source);
        e.mUnknown2B4=mask&0x10;
        SetEntityMesh(e,RResId(id),fallback?&alt:nullptr,mask&1,int(mask),this);
        std::printf(" %d",!e.mDirty.Empty());
        if (mask&0x8000) SetEntityDisplayFlag(e,mask&0x4000);
        Check(e.mDirty.Empty()==sim.mDirty.Empty());
        auto& v=e.mVariable;
        std::printf(" %d%d %d%d %u %d %d",!e.mDirty.Empty(),v.mUnknown119,
                    v.mMesh==&mesh,v.mMesh==&alt,Index(v.mScmResource),
                    mesh.mUnknown84,alt.mUnknown84);
        std::printf(" %d %d",EntitySetting1D8(e),EntityFlag2B4(e));
        for (U i=1;i<=3;++i) std::printf(" %u",U(assets[i].use_count()));
        std::printf(" :");
        if (e.mSpatial) for (const auto& lod:e.mSpatial->lods) std::printf("%u",Index(lod));
    }
};
}
int main(int argc,char** argv) { return meshfixture::Cases<meshfixture::Driver>(argc,argv); }
