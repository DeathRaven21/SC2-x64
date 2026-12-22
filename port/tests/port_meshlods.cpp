#include "meshlods_fixture.h"
#include "MeshCache.h"
#include "ScmFactory.h"
#include "SimVectorCount.h"

namespace meshlods {
using namespace Moho;
struct Spec final : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Native final : ResourceFactoryHost {
    Spec spec;
    RMeshBlueprint blueprint{"test",&spec};
    std::shared_ptr<RScmResource> models[Models+1];
    Mesh* watcher=nullptr;
    unsigned fetched=0;
    void Register(ResourceFactoryBase&) override { std::abort(); }
    void Unregister(ResourceFactoryBase&) override { std::abort(); }
    std::shared_ptr<void> Get(const char* name,ResourceWatcher* listener,gpg::RType* type) override {
        Check(type==gpg::RTYPE_Of<RScmResource>() && listener);
        auto* mesh=dynamic_cast<Mesh*>(listener);
        Check(mesh && (!watcher || mesh==watcher));
        watcher=mesh;
        ++fetched;
        return models[Index(name)];
    }
    static void Setup() {
        SCM_RegisterReflection();
        Check(SimVectorAppendCapacity<4>(0x3ffffffe)==0x3fffffff);
        try { SimVectorAppendCapacity<4>(0x3fffffff); Check(false); }
        catch (const std::length_error& e) { Check(std::string(e.what())=="vector<T> too long"); }
    }
    static void Finish() {}
    static void Insert() {
        Mesh::LevelList levels;
        for (U i=0;i<31;++i) {
            auto level=std::make_unique<Mesh::Level>();
            level->cutoff=float(i+1);
            Mesh::InsertLevel(levels,(trial+13*i)%(i+1),std::move(level));
        }
        std::printf("%u ",U(levels.capacity()));
        for (auto& level:levels) std::printf("%02x",U(level->cutoff));
    }
    void Set(const Description& d) {
        auto& levels=blueprint.mLODs;
        levels.clear();
        for (U i=0;i<d.count;++i) {
            auto& level=levels.emplace_back();
            level.mMeshName=Paths[d.paths[i]];
            level.mLODCutoff=d.cutoffs[i];
            level.mOrdinal=i+5;
            level.mLODReduceImmune=(i+trial)&1;
        }
        fetched=0;
    }
    U Identify(const std::shared_ptr<RScmResource>& resource) {
        for (U i=0;i<=Models;++i) if (models[i]==resource) return i;
        std::abort();
    }
    void Trace(Mesh& mesh,const Description& d) {
        Check(mesh.Blueprint()==&blueprint && fetched==d.count && (!fetched || watcher==&mesh));
        Check(mesh.Levels().size()==d.count);
        std::printf(" %u:%u ",d.count,U(mesh.Levels().capacity()));
        for (U i=0;i<d.count;++i) {
            const auto& level=*mesh.Levels()[i];
            Check(level.owner==&mesh);
            auto& source=blueprint.mLODs[i];
            source.mMeshName.clear();
            const auto& copy=*level.blueprint;
            Level(Identify(level.geometry),Identify(level.primary),Index(copy.mMeshName.c_str()),
                  U(copy.mOrdinal),copy.mLODReduceImmune,Bits(level.cutoff),level.last);
        }
        if (d.complete) std::printf("bones%u ",mesh.MaxBones());
        for (U i=0;i<Models;++i) std::printf("%u,",U(models[i].use_count()));
    }
    void Load() {
        for (U i=0;i<Models;++i) {
            GenerateModel(i);
            models[i]=RScmResource::Create(Paths[i],gpg::CopyMemBuffer(file.data(),unsigned(file.size())));
            Check(bool(models[i]));
        }
        {
            Description initial(0);
            Set(initial);
            Mesh mesh(*this,{&blueprint,{},false});
            Trace(mesh,initial);
            for (U pass=1;pass<4;++pass) {
                Description next(pass);
                Set(next);
                mesh.OnChanged(Paths[0]);
                Trace(mesh,next);
            }
        }
        for (U i=0;i<Models;++i) Check(models[i].use_count()==1);
    }
};
} // namespace meshlods

int main(int argc,char** argv) { return meshlods::Run<meshlods::Native>(argc,argv); }
