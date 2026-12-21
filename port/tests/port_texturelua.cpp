#include "ai_brain_lua.h"
#include "texturelua_fixture.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/EntityTextureLua.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/MeshBlueprint.h"
#include "../src/moho/TextureScroller.h"
#include <windows.h>

namespace texturelua {
using namespace aibrain64;
struct Native : Host {
    Vm game{*this};
    EntityLuaBindings entities{game.groups};
    EntityTextureLuaBindings bindings{game.groups};
    RMeshBlueprint mesh{"visual",&rules};
    Entity actor{&sim};
    Native() {
        game.Describe("SetTextureSetByName","moho.entity_methods",true);
        game.Initialize(init);
        sim.mLua=game.L;
        Check(actor.CScriptObject::Attach(Global(game.L,"actor")));
        mesh.mLODs.resize(1);
        auto& sets=mesh.mLODs.front().mMaterialSets;
        sets.resize(4);
        for (U i=0;i<4;++i) sets[i].mName=names[i];
    }
    void Step(U i) {
        actor.mVariable.mMesh=i/20%3 ? &mesh:nullptr;
        aibrain64::Run(game.vm,"sample("+std::to_string(i)+")");
        std::printf("%s %x ",Result(game.vm).c_str(),U(actor.mVariable.mUnknown110));
        if (actor.mSpatial && actor.mSpatial->scroller)
            for (auto& s:actor.mSpatial->scroller->mScrollers) Trace(&s,41);
        auto& uv=actor.mVariable.mUVManipulators;
        Trace(uv.begin(),U(uv.size()*sizeof(uv[0])));
    }
};
} // namespace texturelua

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return texturelua::Cases<texturelua::Native>(argc,argv);
}
