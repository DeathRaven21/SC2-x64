#include "unitvisibility_fixture.h"
#include "../src/moho/UnitVisibility.h"
#include "../src/moho/ScmFactory.h"
#include "../src/moho/UnitBlueprint.h"

namespace unitvisibility {
using namespace Moho;
using namespace Moho::draw;
struct Spec final : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Host final : ResourceFactoryHost {
    void Register(ResourceFactoryBase&) override { std::abort(); }
    void Unregister(ResourceFactoryBase&) override { std::abort(); }
    std::shared_ptr<void> Get(const char*,ResourceWatcher*,gpg::RType*) override { std::abort(); }
};

struct Native {
    static void Test(const Sample& s) {
        Spec spec;
        Host host;
        RMeshBlueprint bp("unitmesh",&spec);
        bp.mReflectInWater=s.reflect;
        auto& level=bp.mLODs.emplace_back();
        level.mLODCutoff=s.cutoff;
        level.mMaterialSets.emplace_back().mMaterials.resize(1);
        RUnitBlueprint entity("entity",&spec);
        Generate(17);
        U offset=Get(file.data()+16);
        for (U i=0;i<Get(file.data()+24);++i) {
            float sign=i?1.f:-1.f,vertex[]{2*sign,sign,1.5f*sign};
            std::memcpy(file.data()+offset+i*68,vertex,12);
        }
        auto source=RScmResource::Create("unit.scm",gpg::CopyMemBuffer(file.data(),U(file.size())));
        Check(source && source->Size()==4.8f);
        Camera camera;
        camera.world.Reset();
        camera.world.planes.InsertRange(camera.world.planes.mStart,s.clip,s.clip+s.planes);
        camera.world.Rebuild();
        for (int j=0;j<3;++j) camera.inverseView.row[2][j]=-s.direction[j];
        camera.scaled=s.scaled;
        std::vector<UserMesh> actors(s.models.size());
        UnitVisibility view(128,128);
        for (U i=0;i<s.models.size();++i) {
            auto& info=s.models[i];
            auto& mesh=actors[i];
            VTransform start;
            std::memcpy(&start,info.start,28);
            std::memcpy(&mesh.transform,info.end,28);
            mesh.scale=info.scale;
            mesh.resource=source;
            entity.mCullVolumeScaleX=info.cull.x;
            entity.mCullVolumeScaleY=info.cull.y;
            entity.mCullVolumeScaleZ=info.cull.z;
            view.Set({&mesh,&bp,false,0,info.color,7},start,mesh.transform,&entity);
            if (!info.hidden) mesh.SelectGeometry(bp,source,0,host,camera);
        }
        for (auto& m:view.Query(camera)) std::printf(" %u",U(m.mesh-actors.data()));
        std::printf(" groups");
        UnitQueue queue;
        view.Build(queue,camera,trial+1,1,s.pass,0);
        for (const auto& g:queue.groups) {
            std::printf(" %u/%d/%u",g.key.primaryColor,g.key.water,U(g.models.size()));
            for (auto* m:g.models) {
                Check(m->tick==trial+1 && m->fraction==1);
                std::printf(":%u",U(m-actors.data()));
            }
        }
        for (U i=0;i<s.models.size();i+=2) view.Remove(actors[i]);
        std::printf(" remove");
        for (auto& m:view.Query(camera)) std::printf(" %u",U(m.mesh-actors.data()));
        view.Clear();
        Check(view.Query(camera).empty());
    }
};
} // namespace unitvisibility

int main(int argc,char** argv) {
    return unitvisibility::Run<unitvisibility::Native>(argc,argv);
}
