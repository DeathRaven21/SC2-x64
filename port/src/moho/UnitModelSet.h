#pragma once
#include "UnitVisibility.h"
#include "UserModelView.h"
#include "UserOrnaments.h"

namespace Moho::draw {

// Persistent render instances belong to one player view. Prepare samples
// that view once. The depth, color and reflection passes can share it.
class UnitModelSet {
public:
    UnitModelSet(int width,int height) : visibility(width,height) {}
    void Prepare(UserFrameReceiver&,ResourceFactoryHost&,const Camera&,float fraction,
                 const UserMeshOptions& settings={});
    void Build(UnitQueue& queue,unsigned pass,float water,const TerrainLights* lights=nullptr) const {
        queue.Build(visible,pass,water,lights);
    }
    const UserMesh* Find(unsigned id) const;
    UserMesh* LookupMesh(const UserEntity&);                                   // current owner, including culled meshes
    UserModelView Inspect(const UserFrameReceiver::Record&);
    const std::vector<UnitQueue::Object>& Visible() const { return visible; }
    std::size_t Count() const { return visible.size(); }
    void Clear();
private:
    struct Entry {
        ScopedWeakPtr<UserEntity> owner;
        UserMesh model;
        UserOrnaments ornaments;
        bool sampled=false,drawn=false;
    };
    std::map<unsigned,Entry> entries;
    UnitVisibility visibility;
    std::vector<UnitQueue::Object> visible;
    unsigned stamp=0;
};
} // namespace Moho::draw
