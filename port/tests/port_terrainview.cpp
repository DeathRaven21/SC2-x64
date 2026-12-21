#include "gpg/Bdf.h"
#include "../src/moho/Camera.h"
#include "../src/moho/TerrainMesh.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "terrainview_fixture.h"

namespace terrainview {
using namespace Moho;
struct View {
    std::vector<std::string> preloads{"sentinel"};
    std::unique_ptr<TerrainMesh> scene;
    explicit View(File& file) : scene(TerrainMesh::Load(file,&preloads)) {
        Check(scene!=nullptr);
        file.Unload();
    }
    void Describe() const {
        auto& vertices=scene->Vertices();
        auto& indices=scene->Indices();
        Print(U(scene->Chunks().size()));Print(U(vertices.size()));Print(U(indices.size()));
        Print(Digest(vertices.data(),32*vertices.size()));
        Print(Digest(indices.data(),4*indices.size()));
        Print(U(preloads.size()));
        for (auto& path:preloads) Trace(path.c_str());
        for (auto& chunk:scene->Chunks()) {
            auto& t=chunk.tree;
            Check(t.mesh.vertices==vertices.data() && t.mesh.indices==indices.data() && t.mesh.stride==32);
            Print(t.mesh.baseVertex);Print(t.mesh.baseIndex);Print(t.centroid);
            Print(t.root->box);Print(t.root->triangles);
            auto& m=chunk.material;
            Trace(m.name.c_str());Trace(m.effect.c_str());Trace(m.technique.c_str());
            Trace(m.state.c_str());Print(m.scrollU);Print(m.scrollV);Print(U(m.defines.size()));
            for (auto& d:m.defines) { Trace(d.first.c_str());Trace(d.second.c_str()); }
            for (auto& name:m.textures) Trace(name?name->c_str():nullptr);
            Print(U(m.water));Print(U(m.infinite));Print(U(m.reflect));
        }
    }
    bool Cull(draw::Camera& camera,Vector3 origin,unsigned view,bool& reflect) {
        return scene->Cull(camera,origin,view,reflect);
    }
    void TraceViews() const {
        for (auto& chunk:scene->Chunks()) for (auto& v:chunk.visible) {
            Print(U(v.size()));
            for (auto& range:v) Print(range);
        }
    }
};
void RejectMalformed() {
    Reader input;
    for (unsigned i=1;i<=10;++i) {
        Generate(input,1,i);
        File file(input);
        std::int64_t ticks=0;
        U bytes=0;
        Check(!file.Load("invalid",ticks,bytes));
        std::vector<std::string> paths{"before"};
        Check(!TerrainMesh::Load(file,&paths) && paths.size()==1);
    }
}
} // namespace terrainview
int main(int argc,char** argv) {
    terrainview::RejectMalformed();
    return terrainview::Run<terrainview::View,Moho::draw::Camera>(argc,argv);
}
