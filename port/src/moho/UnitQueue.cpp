#include "UnitQueue.h"
#include "UserModelView.h"
#include "GameSort.h"
#include "TerrainDraw.h"
#include <cmath>

namespace Moho::draw {

bool UnitQueue::Key::operator<(const Key& rhs) const {
    if (sortOrder!=rhs.sortOrder) return sortOrder<rhs.sortOrder;
    if (animated!=rhs.animated) return animated<rhs.animated;
    if (lod!=rhs.lod) return std::less<const RMeshBlueprintLOD*>()(lod,rhs.lod);
    if (lights!=rhs.lights) return lights<rhs.lights;
    if (textureSet!=rhs.textureSet) return textureSet<rhs.textureSet;
    if (primaryColor!=rhs.primaryColor) return primaryColor<rhs.primaryColor;
    if (secondaryColor!=rhs.secondaryColor) return secondaryColor<rhs.secondaryColor;
    return water<rhs.water;
}

namespace {
struct Candidate {
    const TerrainLight* light;
    float score;
    bool operator<(const Candidate& other) const { return score<other.score; }
};
} // namespace

unsigned TerrainLights::ForUnit(const Box3f& box,float radius,UserMesh& mesh) const { // 0x9d4e00
    BoundsTree::Results hits;
    tree.Query(box,hits,true);
    std::vector<Candidate> candidates;
    for (auto* p:hits) {
        auto& light=*static_cast<const TerrainLight*>(p);
        if (!light.affectsTerrain || std::fabs(light.radius)<1.e-6f) continue;
        auto delta=light.position-box.center;
        long double length=std::sqrt(static_cast<long double>(delta.DotReverse(delta)));
        if (!(static_cast<long double>(radius)+light.radius>length)) continue;
        float distance=float(length);
        float dot=distance<1.e-6f?1.f:light.direction.DotReverse(delta*(1.f/distance));
        float score=distance/light.radius-light.radius*.1f+(dot+1.f)*.5f;
        candidates.push_back({&light,score});
    }
    GameSort(candidates.begin(),candidates.end(),int(candidates.size()));        // 0x9d8270
    mesh.lights={};
    unsigned count=unsigned(std::min<std::size_t>(2,candidates.size()));
    for (unsigned i=0;i<count;++i) {
        const auto& light=*candidates[i].light;
        mesh.lights[i]=UserMesh::Light{light.position,light.radius,light.index};
    }
    return count;
}

void UnitQueue::Build(const std::vector<Object>& objects,unsigned pass,float waterHeight,
                      const TerrainLights* lighting) {
    groups.clear();
    std::vector<Entry> entries;
    entries.reserve(objects.size());
    for (const auto& object:objects) {
        auto* model=object.blueprint;
        if (pass==2 && (!model || !model->mReflectInWater)) continue;
        if (!object.mesh) continue;
        auto& mesh=*object.mesh;
        if (!mesh.lod || !mesh.resource) continue;
        auto [box,radius]=SampleModelBounds(mesh);
        unsigned lights=0;
        if (pass==0) {
            if (lighting) lights=lighting->ForUnit(box,radius,mesh);
            else mesh.lights={};
        }
        int water=(waterHeight>box.center.y-radius?1:0)|(box.center.y+radius>waterHeight?2:0);
        entries.push_back({{model?model->mSortOrder:0,object.animated,mesh.lod,lights,
                            object.textureSet,object.primaryColor,object.secondaryColor,water},&mesh});
    }
    GameSort(entries.begin(),entries.end(),int(entries.size()));               // 0x9e8510
    for (auto it=entries.begin();it!=entries.end();) {
        auto end=std::upper_bound(it,entries.end(),*it);                       // 0x9e8680
        auto& group=groups.emplace_back();
        group.key=it->key;
        group.models.reserve(std::size_t(end-it));
        while (it!=end) group.models.push_back((it++)->mesh);
    }
}
} // namespace Moho::draw
