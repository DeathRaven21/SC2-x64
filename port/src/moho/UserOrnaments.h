#pragma once
#include "UnitQueue.h"
#include "UserMeshMotion.h"

namespace Moho {

// Mirrors the attachment slots of a single player-side entity. Blueprint
// references are borrowed from the session and models own their SCM handles.
class UserOrnaments {
public:
    struct Item {
        unsigned id=0;
        const RMeshBlueprint* blueprint=nullptr;
        int bone=-1;
        VTransform offset{{1,0,0,0},{}};
        bool keepOrientation=false,visible=false;
        UserMeshMotion motion;
        UserMesh model;
    };

    void Sync(const SSTIEntityVariableData&,UserMesh* parent,ResourceFactoryHost&,unsigned tick);
    void Collect(UserMesh& parent,ResourceFactoryHost&,const draw::Camera&,unsigned tick,float fraction,
                 std::vector<draw::UnitQueue::Object>& out,const UserMeshOptions& options={});
    std::size_t Size() const { return items.size(); }
    const Item& operator[](std::size_t i) const { return *items.at(i); }
private:
    std::vector<std::unique_ptr<Item>> items;
};
} // namespace Moho
