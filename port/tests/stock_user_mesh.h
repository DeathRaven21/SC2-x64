#pragma once
#include "stock_build_input.h"
#include "../src/moho/UserMesh.h"
#include "../src/moho/ResourceManager.h"

namespace stockmesh {
using namespace Moho;

// Call within stockbuild::WithSession. Keep the player's rules and resources
// alive through all the draws that use these borrowed material descriptors.
inline std::map<unsigned,UserMesh> Collect(const stockworld::Session& s,const draw::Camera& camera) {
    std::map<unsigned,UserMesh> result;
    const auto& records=s.receiver.Entries();
    for (auto* e:s.receiver.Visible(camera)) {
        auto id=e->mId.value;
        if (((id>>20)&255)!=s.orders.view.army || !s.receiver.FindUnit({id})) continue;
        auto inserted=result.try_emplace(id);
        auto& mesh=inserted.first->second;
        if (!mesh.Update(records.at(id),ResourceManager::Get(),camera,unsigned(s.receiver.tick),1.f))
            result.erase(inserted.first);
    }
    return result;
}
} // namespace stockmesh
