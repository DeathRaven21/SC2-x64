#include "../src/moho/SceneView.h"
#include "scenefx_fixture.h"

namespace scenefx {
using namespace Moho::draw;
struct Sink {
    Camera camera;
    void SetViewport(const gpg::gal::Viewport& v) {
        View(v.x,v.y,v.width,v.height,Bits(v.minDepth),Bits(v.maxDepth));
    }
    void Sky(const Camera& c) { Check(&c==&camera);std::printf(" sky"); }
    void Units(const Camera& c,bool water,U layers,U mask) {
        Check(&c==&camera);
        std::printf(" units%u,%u,%u",unsigned(water),layers,mask);
    }
    void Bones(bool names) { std::printf(" bones%u",unsigned(names)); }
    void Bounds() { std::printf(" B"); }
    void Animations() { std::printf(" A"); }
    void AnimationList() { std::printf(" L"); }
    void Sounds() { std::printf(" S"); }
    void Axes() { std::printf(" X"); }
};
static void Test(const Sample& s) {
    SceneView v;
    Sink sink;
    Moho::WindowSize size{int(s.width),int(s.height)};
    v.Select(s.head,size,nullptr);
    v.Restore(sink);
    sink.camera.SetViewport({s.origin[0],s.origin[1]},{s.size[0],s.size[1]});
    v.Select(s.head,size,&sink.camera);
    using S=SceneRenderSettings;
    bool* flags[]{&S::showSkeletons,&S::showBoneNames,&S::showBoneBounds,&S::showAnimInfo,
                  &S::showUserThreadAnimInfo,&S::showSoundInfo,&S::showEntityRoot};
    for (U i=0;i<7;++i) *flags[i]=(trial>>i)&1;
    v.DrawSky(sink);
    v.DrawUnits(sink,trial&128,false);
    v.DrawUnits(sink,trial&128,true);
    v.Diagnostics(sink);
}
} // namespace scenefx
int main(int argc,char** argv) { return scenefx::Run(argc,argv,scenefx::Test); }
