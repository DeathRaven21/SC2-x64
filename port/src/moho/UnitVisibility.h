#pragma once
#include "UnitQueue.h"
#include "UserMeshMotion.h"
#include <map>

namespace Moho::draw {

// The render tree contains models, including attachments. A separate tree
// indexes the selectable user objects, whose box offsets need not match.
class UnitVisibility {
public:
    UnitVisibility(int width,int height) { tree.Resize(width,height); }

    // The caller owns the mesh and its catalog entry until Remove or Clear.
    void Set(UnitQueue::Object,const VTransform& previous,const VTransform& current,
             const REntityBlueprint* entity=nullptr,float fadeDistance=MeshSettings::dissolve);
    void Remove(const UserMesh& mesh) { models.erase(&mesh); }
    void Clear() { models.clear(); }
    std::vector<UnitQueue::Object> Query(const Camera&) const;
    void Build(UnitQueue&,const Camera&,unsigned tick,float fraction,unsigned pass,
               float waterHeight,const TerrainLights* lights=nullptr) const;
private:
    struct Entry {
        UnitQueue::Object object;
        SpatialTreeEntry spatial;
        UserMeshMotion motion;
        std::weak_ptr<RScmResource> geometry;
        gpg::Vector3 cullScale{1,1,1};
        float order=-1;
    };
    SpatialTree tree;
    std::map<const UserMesh*,Entry> models;
};
} // namespace Moho::draw
