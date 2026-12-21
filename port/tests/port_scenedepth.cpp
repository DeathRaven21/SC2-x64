#include "../src/moho/SceneDepth.h"
#include "scenedepth_fixture.h"

namespace depthcheck {
using namespace Moho::draw;
struct Host {
    const Case& input;
    const Camera& view;
    unsigned state=0;
    void BindDepth(U head) { Event(1,head); }
    void Viewport(U x,U y,U w,U h,float nearZ,float farZ) {
        Check(!x && !y && !nearZ && farZ==1);
        Event(2,w,h);
    }
    void Clear(bool a,bool b,bool c,U color,float z,U stencil) {
        Check(a && b && c && !color && z==1 && !stencil);
        Event(3);
    }
    void SetOrthoDepth(const gpg::Vector4& value) { Constant(value); }
    void Terrain(const Camera& camera,const TerrainLayer& layer) {
        Check(&camera==&view && layer.view==0 && !layer.blend);
        Event(5,layer.water,U(layer.phase),layer.targets.fogIntel!=nullptr);
    }
    bool IsHeadDepth(U head) { Event(6,head);return input.headDepth; }
    bool Decals(const Camera& camera,U head) {
        Check(&camera==&view);
        Event(7,head);
        return input.decals;
    }
    void Override(const char* name) {
        state=0;
        if (!name || !input.states) return;
        if (!std::strcmp(name,"DepthOutState")) state=1;
        else if (!std::strcmp(name,"DepthFogOfWarOutState")) state=2;
        else Check(false);
    }
    void Objects(const Camera& camera,gpg::gal::RenderTarget* fog,bool water,U mode) {
        Check(&camera==&view);
        Event(8,water,mode,fog!=nullptr,state);
    }
};
bool Draw(const Case& in) {
    Camera camera;
    in.Set(camera);
    Host host{in,camera};
    SceneDepth pass{in.head,in.width,in.height,in.terrain,in.objects,in.water,in.visibility,in.postprocess,
        in.fog?reinterpret_cast<gpg::gal::RenderTarget*>(&camera):nullptr};
    auto live=pass.Draw(camera,host);
    Check(!host.state);
    return live;
}
} // namespace depthcheck
int main(int argc,char** argv) { return depthcheck::Loop(argc,argv,depthcheck::Draw); }