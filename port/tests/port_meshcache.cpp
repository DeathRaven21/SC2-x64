#include "meshcache_fixture.h"
#include "MeshCache.h"
#include "MeshMaterial.h"

namespace meshcache {
using namespace Moho;
struct Host final : ResourceFactoryHost {
    void Register(ResourceFactoryBase&) override { std::abort(); }
    void Unregister(ResourceFactoryBase&) override { std::abort(); }
    std::shared_ptr<void> Get(const char*,ResourceWatcher*,gpg::RType*) override { std::abort(); }
};
struct Spec final : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Native {
    Spec spec;
    Host host;
    std::array<std::unique_ptr<RMeshBlueprint>,8> blueprints;
    MeshMaterial surfaces[3];
    std::shared_ptr<MeshMaterial> materials[4];
    std::shared_ptr<Mesh> models[Count];
    MeshCache cache;
    static void Setup() {
        Spec spec;
        Host host;
        RMeshBlueprint bp("test",&spec);
        std::shared_ptr<Mesh> survivor;
        {
            MeshCache cache;
            Check(!cache.Get(host,{nullptr,{},false}));
            survivor=cache.Get(host,{&bp,{},false});
            Check(survivor.use_count()==1 && cache.Size()==1);
        }
        Check(survivor->Blueprint()==&bp);
        survivor.reset();
        MeshCache::CheckCount(0x9249247);
        try { MeshCache::CheckCount(0x9249248); Check(false); }
        catch (const std::length_error& e) { Check(std::string(e.what())=="map/set<T> too long"); }
    }
    static void Finish() {}
    Native() {
        for (auto& bp:blueprints) bp=std::make_unique<RMeshBlueprint>("test",&spec);
        std::sort(blueprints.begin(),blueprints.end());
        for (U i=1;i<4;++i) materials[i]=std::shared_ptr<MeshMaterial>(surfaces+i-1,[](MeshMaterial*){});
    }
    MeshKey Key(U i) {
        Id id(i);
        return {blueprints[id.blueprint].get(),materials[id.material],id.animated};
    }
    void Compare(U i,U j) { Check((Key(i)<Key(j))==(i<j)); }
    void Get(U i) {
        MeshKey key=Key(i);
        auto found=cache.Find(key);
        Check(found==models[i]);
        auto value=cache.Get(host,key);
        Check(value && value->Blueprint()==key.blueprint && value->Levels().empty());
        Check(std::get_deleter<MeshCache::Deleter>(value)!=nullptr);
        if (models[i]) Check(value==models[i]);
        else models[i]=value;
    }
    void Drop(U i) {
        Check(models[i].use_count()==1);
        models[i].reset();
        Check(!cache.Find(Key(i)));
    }
    void Refresh(U i) {
        models[i]->OnChanged("asset.scm");
        Check(models[i]->MaxBones()==0 && models[i]->Blueprint()==Key(i).blueprint);
    }
    void Snapshot() {
        std::printf(" %u:%u,%u,%u",U(cache.Size()),U(materials[1].use_count()),
                    U(materials[2].use_count()),U(materials[3].use_count()));
    }
};
} // namespace meshcache

int main(int argc,char** argv) { return meshcache::Run<meshcache::Native>(argc,argv); }
