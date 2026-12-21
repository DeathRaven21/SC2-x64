#include "unitqueue_fixture.h"
#include "../src/moho/UnitQueue.h"
#include "../src/moho/GameSort.h"
#include "../src/moho/TerrainDraw.h"
#include "../src/moho/SharedRandom.h"

namespace unitqueue {
using namespace Moho;
using namespace Moho::draw;
static_assert(sizeof(TerrainLight)==36);
struct Spec final : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Native {
    SharedRandom random{Seconds,Ticks};
    std::shared_ptr<RScmResource> source;
    UnitQueue queue;
    Native() {
        Generate(17);
        U offset=Get(file.data()+16);
        for (U i=0;i<Get(file.data()+24);++i) {
            float sign=i?1.f:-1.f,vertex[]{2*sign,sign,1.5f*sign};
            std::memcpy(file.data()+offset+i*68,vertex,12);
        }
        source=RScmResource::Create("unit.scm",gpg::CopyMemBuffer(file.data(),U(file.size())));
        Check(source && source->Size()==4.8f);
    }
    void Test(const Sample& s) {
        Spec spec;
        std::array<std::unique_ptr<RMeshBlueprint>,6> materials;
        std::array<RMeshBlueprintLOD,6> levels;
        for (U i=0;i<6;++i) {
            auto& m=materials[i];
            m=std::make_unique<RMeshBlueprint>("queue",&spec);
            m->mSortOrder=s.materials[i].order;
            m->mReflectInWater=s.materials[i].reflection;
        }
        std::vector<TerrainLight> lights(s.lights.size());
        TerrainLights tree(&random);
        for (U i=0;i<s.lights.size();++i) {
            auto& v=s.lights[i];
            auto& p=lights[i];
            std::memcpy(&p.position,v.center,12);
            std::memcpy(&p.direction,v.dir,12);
            p.radius=v.radius;
            p.affectsTerrain=v.enabled;
            p.index=std::uint8_t(v.index);
            gpg::AxisAlignedBox box;
            std::memcpy(&box,v.bounds,sizeof box);
            tree.Add(p,box);
        }
        std::vector<UserMesh> meshes(s.models.size());
        std::vector<UnitQueue::Object> objects;
        for (U i=0;i<s.models.size();++i) {
            auto& v=s.models[i];
            auto& m=meshes[i];
            m.resource=source;
            m.lod=&levels[v.lod];
            m.scale=v.scale;
            std::memcpy(&m.transform,v.root,28);
            objects.push_back({&m,materials[v.lod].get(),v.animated,v.set,v.first,v.second});
        }
        queue.Build(objects,s.pass,s.water,&tree);
        std::vector<UnitQueue::Entry> items;
        for (const auto& group:queue.groups) {
            auto& k=group.key;
            Group(U(group.models.size()),U(k.lod-levels.data()),k.sortOrder,k.animated,k.lights,
                  k.textureSet,k.primaryColor,k.secondaryColor,k.water);
            for (auto* p:group.models) {
                auto id=U(p-meshes.data());
                Member(id,p->lights[0]?p->lights[0]->index:0,p->lights[1]?p->lights[1]->index:0);
                items.push_back({k,&meshes[id]});
            }
        }
        // Force the exhausted-budget heap on the same sorted entries.
        GameSort(items.begin(),items.end(),0);
        std::printf(" heap");
        for (auto& item:items) std::printf(" %u",U(item.mesh-meshes.data()));
    }
};
} // namespace unitqueue

int main(int argc,char** argv) { return unitqueue::Run<unitqueue::Native>(argc,argv); }
