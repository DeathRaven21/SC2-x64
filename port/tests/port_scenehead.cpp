#include "scenehead_fixture.h"
#include "../src/moho/SceneWorld.h"

namespace scenehead {
using namespace Moho;
using namespace Moho::draw;
struct Environment {
    static auto Value(U i) { Step('m',i);return sample->environment[i]; }
    static gpg::Vector3 V3(U i) { auto p=Value(i);return {p[0],p[1],p[2]}; }
    static gpg::Vector4 V4(U i) { auto p=Value(i);return {p[0],p[1],p[2],p[3]}; }
    static auto SunDirection() { return V3(0); }
    static auto ShadowColor() { return V4(1); }
    static auto SunColor() { return V4(2); }
    static auto PointCloudPos() { return V3(3); }
    static auto PointCloudScale() { return V3(4); }
    static auto Parameter1D0() { return Value(5)[0]; }
    const auto& Map() const { return *this; }
    static gpg::AxisAlignedBox Bounds() {
        auto p=Value(6);
        return {{p[0],p[1],p[2]},{p[3],p[4],p[5]}};
    }
    static auto ParametersA() { return sample->fog[0]; }
    static auto ParametersB() { return sample->fog[1]; }
    static float ParameterC4() { return 7; }
    static U Width() { return sample->MapWidth(); }
    static U Height() { return sample->MapHeight(); }
    static bool HasWater() { return sample->Flag(10); }
    static float WaterElevation() { return sample->Plane(); }
    static bool Flag(U i) { return sample->Enabled(3+i); }
    static auto WaterMovement(U i) { return V3(10+i); }
    static auto WaterColor() { return V4(16); }
    static auto WaterScales() { return V4(17); }
    static auto WaterLighting() { return V4(18); }
    static auto WaterDepth() { return V4(19); }
    static auto WaterWhiteCap() { return V3(20); }
    static auto WaterWaves() { return V4(21); }
    static auto WindDirection() { return V3(7); }
};
struct View final : ViewportIndicators {
    U index=0;
    Camera projection;
    const Camera& Projection() const override { Step('p',index);return projection; }
    bool SuppressLabels() const override { Step('q',index);return sample->Suppress(index); }
};

struct Native {
    using D=CD3DDevice;
    SceneHead scene;
    Environment environment;
    bool drawingUI=false;
    View views[4];
    void Atlas(bool on) { drawingUI=on; }
    void WaterQuality(int water) {
        Check(drawingUI);
        Levels(D::graphicsFidelity,D::shadowFidelity,water);
    }
    void StartUI(U head) { if (sample->Flag(8)) Step('u',head); }
    void FinishUI(U head) { if (sample->Flag(8)) Step('f',head); }
    void Wireframe(bool on) { Step('w',on); }
    void Begin() { Step('b'); }
    void Clear(U head) { Step('c',head); }
    void RefreshRanges() { if (sample->Session()) Step('r'); }
    const Environment* World() const { return sample->World()?&environment:nullptr; }
    void Set(ShaderSemantic key,gpg::Vector3 v) { scenehead::Set(U(key),&v.x,3); }
    void Set(ShaderSemantic key,gpg::Vector4 v) { scenehead::Set(U(key),&v.x,4); }
    static auto FogHeight() { auto v=sample->environment[8];return SceneHead::HeightBand(v[0],v[1],v[2]); }
    static auto IntelHeight() { auto v=sample->environment[9];return SceneHead::HeightBand(v[0],v[1],v[2]); }
    WindowSize HeadSize(U head) { Step('d',head);return {int(sample->width),int(sample->height)}; }
    void ScreenOffset(float x,float y) {
        float v[]{x,y};
        scenehead::Set(U(ShaderSemantic::ScreenTexOffset),v,2);
    }
    void Tile(Camera&,int row,int col) {
        Check(row==sample->Row() && col==sample->Col());
        Step('t');Step('a');
    }
    const Camera* active=nullptr;
    void Current(ViewportIndicators* v,const Camera* c) { Check(bool(v)==bool(c));active=c; }
    void DrawView(ViewportIndicators&,const SceneView& v,gpg::Vector3 sun) {
        Check(active && v.camera==active && !drawingUI);
        SceneWorld::Draw(*this,environment,v,sun,D::waterFidelity);
    }
    #include "scene_world.inc"
    void Hud(U head,WindowSize) { Step('h',head); }
    void End() { Step('e'); }
    void Reset() { Step('z'); }
    void Dump() { Step('g'); }
    void Apply(const Sample& t) {
        using S=SceneRenderSettings;
        D::graphicsFidelity=t.levels[0]; D::graphicsFidelitySupported=t.levels[1];
        D::shadowFidelity=t.levels[2]; D::shadowFidelitySupported=t.levels[3];
        D::waterFidelity=t.levels[4]; D::waterFidelitySupported=t.levels[5];
        S::renderNothing=t.Nothing();
        S::oblivion=t.Oblivion();
        S::ui=t.UI();
        S::showWireframe=t.Flag(5);
        S::ranges=t.Range();
        S::hideSecondary=t.Flag(6);
        S::debugShadowColor=t.Flag(7);
        S::shadowColor=t.color;
        WorldCase(t);
        ScreenSnapSettings::snap=t.Snap();
        ViewportList::List list;
        for (U i=0;i<t.count;++i) {
            views[i].index=i;
            list.push_back({&views[i],int(t.Target(i)),0});
        }
        drawingUI=false;
        scene.Submit(*this,t.head,list,t.Row(),t.Col());
        Check(drawingUI);
        State(scene.view.head,scene.view.display.width,scene.view.display.height);
    }
};
} // namespace scenehead
#include "scene_display.inc"
int main(int argc,char** argv) {
    scenehead::DisplayCheck();
    return scenehead::Run<scenehead::Native>(argc,argv);
}
