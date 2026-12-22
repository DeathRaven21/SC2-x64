#include "WldTerrainState.h"

namespace Moho {
CWldTerrainRes::CWldTerrainRes() : mState(std::make_unique<State>()) {}
CWldTerrainRes::CWldTerrainRes(STIMap& borrowed) : CWldTerrainRes() { mMap=&borrowed; }
CWldTerrainRes::~CWldTerrainRes()=default;

std::unique_ptr<CWldTerrainRes> CWldTerrainRes::Create() {
    return std::make_unique<CWldTerrainRes>();
}

void CWldTerrainRes::SetMap(std::unique_ptr<STIMap> map) {
    mState->owned=std::move(map);
    mMap=mState->owned.get();
}
STIMap& CWldTerrainRes::Map() {
    if (!mMap) throw std::logic_error("terrain map is not attached");
    return *mMap;
}
const STIMap& CWldTerrainRes::Map() const {
    if (!mMap) throw std::logic_error("terrain map is not attached");
    return *mMap;
}
draw::SkyDome& CWldTerrainRes::Sky() { return mState->sky; }
const draw::SkyDome& CWldTerrainRes::Sky() const { return mState->sky; }
TerrainMesh* CWldTerrainRes::Mesh() const { return mState->mesh.get(); }
draw::GroundDecalAtlas* CWldTerrainRes::Decals() const { return mState->decals.get(); }

void CWldTerrainRes::QueueHeightChange(gpg::Rect2i area) {
    detail::CheckTerrainChangeCount(mState->changes.size());
    mState->changes.push_back(area);
}
const CWldTerrainRes::PendingAreas& CWldTerrainRes::PendingHeights() const {
    return mState->changes;
}
} // namespace Moho
