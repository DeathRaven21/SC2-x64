#include "gpg/Bdf.h"
#include "WldTerrainRes.h"
#include "TerrainMesh.h"
#include "GroundDecalAtlas.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "worldmesh_fixture.h"

namespace worldmesh {
struct Native {
    Input input;
    static constexpr auto path="entry.win.bdf";
    std::unique_ptr<Moho::CWldTerrainRes> terrain=Moho::CWldTerrainRes::Create();
    bool Load(bool mesh) {
        std::vector<std::string> paths;
        bool ok=mesh?terrain->LoadMesh(input,path,&paths):terrain->LoadDecals(input,path,&paths);
        Paths(paths);
        return ok;
    }
    void Trace() const {
        auto* mesh=terrain->Mesh();
        auto* decals=terrain->Decals();
        Print(U(mesh!=nullptr));Print(U(decals!=nullptr));
        if (mesh) {
            Print(U(mesh->Chunks().size()));
            Print(U(mesh->Vertices().size()));
            Print(U(mesh->Indices().size()));
        }
        if (decals) Print(U(decals->Tree().root!=nullptr));
    }
    void ResetDecals() { terrain->ResetDecals(); }
    void Unload(bool) {
        terrain->UnloadMesh();
        terrain->UnloadDecals();
    }
};
static void RejectMalformed() {
    Native host;
    std::vector<std::string> paths{"sentinel"};
    for (U i=1;i<=10;++i) {
        terrainview::Generate(host.input,i,i);
        Check(!host.terrain->LoadMesh(host.input,Native::path,&paths));
        Check(!host.terrain->Mesh() && paths.size()==1);
    }
    groundmesh::trial=1;
    for (U i=1;i<=9;++i) {
        groundatlas::Generate(i);
        host.input.data.swap(mapbdf::payload);
        Check(!host.terrain->LoadDecals(host.input,Native::path,&paths));
        Check(!host.terrain->Decals() && paths.size()==1);
    }
}
} // namespace worldmesh

int main(int argc,char** argv) {
    worldmesh::RejectMalformed();
    return worldmesh::Run<worldmesh::Native>(argc,argv);
}
