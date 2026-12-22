#include "WldTerrainState.h"
#include "gpg/Bdf.h"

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

// The old resource is discarded before opening its replacement. The
// decoded terrain and atlas own their buffers after the BDF closes.
bool CWldTerrainRes::LoadMesh(gpg::BdfIO& io,const char* path,
                              std::vector<std::string>* preloads) {
    UnloadMesh();
    gpg::Bdf file(io);
    std::int64_t ticks=0;
    unsigned bytes=0;
    if (!path || file.Load(path,ticks,bytes)!=gpg::Bdf::Ok) return false;
    mState->mesh=TerrainMesh::Load(file,preloads);
    return bool(mState->mesh);
}
void CWldTerrainRes::UnloadMesh() { mState->mesh.reset(); }

bool CWldTerrainRes::LoadDecals(gpg::BdfIO& io,const char* path,
                                std::vector<std::string>* preloads) {
    UnloadDecals();
    auto atlas=std::make_unique<draw::GroundDecalAtlas>();
    if (!atlas->Load(io,path,preloads)) return false;
    mState->decals=std::move(atlas);
    return true;
}
void CWldTerrainRes::UnloadDecals() { mState->decals.reset(); }
void CWldTerrainRes::ResetDecals() {
    UnloadDecals();
    mState->decals=std::make_unique<draw::GroundDecalAtlas>();
}

void CWldTerrainRes::QueueHeightChange(gpg::Rect2i area) {
    detail::CheckTerrainChangeCount(mState->changes.size());
    mState->changes.push_back(area);
}
const CWldTerrainRes::PendingAreas& CWldTerrainRes::PendingHeights() const {
    return mState->changes;
}
} // namespace Moho
