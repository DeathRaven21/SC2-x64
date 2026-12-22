#include "UnitQueue.h"
#include "UserModelView.h"
#include "GameSort.h"
#include "SimVectorCount.h"
#include "UnitLightCandidate.h"
#include "DynamicLightStorage.h"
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

unsigned TerrainLights::ForUnit(const Box3f& box,float radius,UserMesh& mesh) const { // 0x9d4e00
    BoundsTree::Results hits;
    tree.Query(box,hits,true);
    std::vector<UnitLightCandidate> candidates;
    for (auto* p:hits) {
        auto& light=*static_cast<const TerrainLight*>(p);
        if (!light.affectsTerrain || std::fabs(light.radius)<1.e-6f) continue;
        auto delta=light.position-box.center;
        long double length=std::sqrt(static_cast<long double>(delta.DotReverse(delta)));
        if (!(static_cast<long double>(radius)+light.radius>length)) continue;
        float distance=float(length);
        float dot=distance<1.e-6f?1.f:light.direction.DotReverse(delta*(1.f/distance));
        InsertLightRecord<12>(candidates,candidates.size(),UnitLightCandidate{&light,distance,dot});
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

UnitQueue::Entry& UnitQueue::Pass::InsertEntry(std::size_t at,Entry value) {
    if (at>entries.size()) throw std::out_of_range("unit queue entry");
    if (entries.size()==entries.capacity())
        entries.reserve(SimVectorAppendCapacity<40>(entries.size()));
    return *entries.insert(entries.begin()+at,value);
}

void UnitQueue::Pass::InsertSpan(std::size_t at,Span value) {
    if (at>spans.size()) throw std::out_of_range("unit queue span");
    if (spans.size()==spans.capacity())
        spans.reserve(SimVectorAppendCapacity<8>(spans.size()));
    spans.insert(spans.begin()+at,value);
}

void UnitQueue::Build(const std::vector<Object>& objects,unsigned pass,float waterHeight,
                      const TerrainLights* lighting) {
    Pass scratch;
    Build(objects,pass,waterHeight,lighting,scratch);
}

void UnitQueue::Build(const std::vector<Object>& objects,unsigned pass,float waterHeight,
                      const TerrainLights* lighting,Pass& scratch) {
    groups.clear();
    scratch.Clear();
    auto& entries=scratch.entries;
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
        scratch.InsertEntry(entries.size(),{{model?model->mSortOrder:0,object.animated,mesh.lod,lights,
                                           object.textureSet,object.primaryColor,object.secondaryColor,water},&mesh});
    }
    scratch.count=unsigned(entries.size());
    GameSort(entries.begin(),entries.end(),int(entries.size()));               // 0x9e8510
    for (auto it=entries.begin();it!=entries.end();) {
        auto end=std::upper_bound(it,entries.end(),*it);                       // 0x9e8680
        scratch.InsertSpan(scratch.spans.size(),{it-entries.begin(),end-entries.begin()});
        it=end;
    }
    for (auto [begin,end]:scratch.spans) {
        auto& group=groups.emplace_back();
        group.key=entries[begin].key;
        group.models.reserve(end-begin);
        for (auto i=begin;i<end;++i) group.models.push_back(entries[i].mesh);
    }
}
} // namespace Moho::draw
