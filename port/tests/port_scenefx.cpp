#include "../src/moho/SceneEffects.h"
#include "../src/moho/SimFrame.h"
#include "scenefx_fixture.h"

namespace scenefx {
using namespace Moho;
struct Target final : ID3DRenderTarget {
    U id;
    explicit Target(U token):id(token) {}
    std::shared_ptr<gpg::gal::RenderTarget> GetTarget() const override { return {}; }
};
struct Sink final : IWorldParticles {
    draw::Camera camera;
    const WorldParticleList* list=nullptr;
    U token=0;
    void SetViewport(const gpg::gal::Viewport& v) {
        View(v.x,v.y,v.width,v.height,Bits(v.minDepth),Bits(v.maxDepth));
    }
    void Stretch(U color,U copy,void* from,void* to,bool filter) {
        Check(!from && !to && !filter);
        Copy(color,copy);
    }
    void Clear() override { std::abort(); }
    void AddBeam(const SWorldBeam&) override { std::abort(); }
    void AddParticle(const SWorldParticle&,ParticleHandle*) override { std::abort(); }
    void AddTrail(const WorldTrail&,TrailHandle*) override { std::abort(); }
    bool HasRefraction() const override { return true; }
    void ClearRefraction() override { std::abort(); }
    void SkipFrame() override { std::printf(" S"); }
    void AddAll(const WorldParticleList& b) override {
        Check(&b==list);
        std::printf(" A%u",token);
    }
    void Draw(const draw::Camera& c,bool underwater,int tick,float fraction) override {
        Check(&c==&camera);
        DrawCall(underwater,tick,Bits(fraction));
    }
    void DrawRefraction(const draw::Camera& c,int tick,float fraction,ID3DRenderTarget* t) override {
        Check(&c==&camera);
        DrawCall(false,tick,Bits(fraction),static_cast<Target*>(t)->id);
    }
};
static void Test(const Sample& s) {
    Sink sink;
    SimFrame frame;
    frame.mTick=s.tick;
    frame.mTickComplete=s.complete;
    if (s.list) frame.mWorldParticles=std::make_shared<WorldParticleList>();
    sink.list=frame.mWorldParticles.get();
    sink.token=s.token;
    draw::EffectView view;
    view.enabled=s.enabled;
    view.Apply(frame,sink);
    sink.SetViewport(view.Viewport(nullptr,s.width,s.height));
    auto& camera=sink.camera;
    camera.SetViewport({s.origin[0],s.origin[1]},{s.size[0],s.size[1]});
    for (bool wet:{true,false}) view.Draw(sink,sink,camera,wet,s.fraction);
    Target target(s.token);
    view.Capture(sink,31+s.head,s.token);
    view.Refract(sink,sink,camera,s.fraction,&target);
}
} // namespace scenefx
int main(int argc,char** argv) {
    return scenefx::Run(argc,argv,scenefx::Test);
}
