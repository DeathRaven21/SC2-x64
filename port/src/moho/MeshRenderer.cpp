#include "MeshRenderer.h"

namespace Moho::draw {
MeshRenderer& MeshRenderer::Get() {
    static MeshRenderer singleton;                                             // 0x10baa30
    return singleton;
}

MeshRenderer::~MeshRenderer() {
    ReleaseStreams();
    owners.Unlink();
}

void MeshRenderer::ResetOwners(bool release) {
    for (auto* node=owners.mNext;node!=&owners;node=node->mNext)
        static_cast<Owner*>(node)->ResetStreams(release);
    for (auto& pass:passes) pass.entries.clear();
}

void MeshRenderer::ReleaseStreams() { ResetOwners(true); }

void MeshRenderer::Reset(bool full) {
    ResetOwners(full);
    if (full) owners.Unlink();
}
} // namespace Moho::draw
