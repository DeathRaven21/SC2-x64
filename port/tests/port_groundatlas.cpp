#include "groundpass_native.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
#include "groundatlas_fixture.h"

namespace groundatlas {
struct NativeAtlas : Native {
    using Native::Native;
    draw::GroundDecalAtlas atlas;
    void Load() {
        mapbdf::Reader input;
        std::vector<std::string> paths;
        Check(atlas.Load(input,"entry.win.bdf",&paths));
        for (auto& s:paths) Text(s.c_str());
        auto& mesh=atlas.Tree().mesh;
        Check(!atlas.Tree().root || (mesh.stride==76 && mesh.vertices && mesh.indices));
    }
    U Project(gpg::Plane* planes,bool enabled) {
        return Native::Project(planes,&atlas,enabled);
    }
    void RestoreHeads() {
        Check(pass.ResizeHead(renderer,1,1280,720));
        pass.ReleaseTargets();
        Check(pass.ResizeHead(renderer,0,1280,720));
    }
    void Reset() {
        atlas.Reset();
        Check(!atlas.Tree().root);
    }
};
static void RejectMalformed() {
    mapbdf::Reader input;
    draw::GroundDecalAtlas atlas;
    std::vector<std::string> paths{"sentinel"};
    trial=1;
    for (U i=1;i<=9;++i) {
        Generate(i);
        Check(!atlas.Load(input,"entry.win.bdf",&paths));
        Check(!atlas.Tree().root && paths.size()==1);
    }
}
} // namespace groundatlas

int main(int argc,char** argv) {
    groundatlas::RejectMalformed();
    return groundmesh::Run(argc,argv,groundatlas::Test<groundatlas::NativeAtlas>);
}
