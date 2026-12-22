#include "scenehud_fixture.h"
#include "../src/moho/SceneHud.h"

namespace hud {
using namespace Moho;
using namespace Moho::draw;
struct Batch {
    gpg::Matrix4 projection{},view{};
    bool pending=false;
    void Select(const char* name) { std::printf(" S%s",name); }
    void Flush() { std::printf(" F");pending=false; }
    void SetProjection(const gpg::Matrix4& m) { if (pending) Flush();projection=m; }
    void SetView(const gpg::Matrix4& m) { if (pending) Flush();view=m; }
};
struct Face {
    void Draw(const char* name,Batch&,TextureUV pos,U color) { Text(name,pos.u,pos.v,color); }
};
struct Native {
    std::shared_ptr<Batch> batch=std::make_shared<Batch>();
    bool hasUI=false;
    Face face;
    void FullViewport(WindowSize s) { Frame(s.width,s.height); }
    Native* GetUI() { return hasUI?this:nullptr; }
    Native* GetNetwork() { return Flag(8)?this:nullptr; }
    void BeforeScenes(U h,Batch&) {
        Check(batch.use_count()==1);
        UI('b',h);
        if (Flag(11)) hasUI=false;
    }
    void Scenes(U h,Batch&,WindowSize) { Check(batch.use_count()==1);UI('s',h); }
    void AfterScenes(U h,Batch&) { Check(batch.use_count()==1);UI('a',h); }
    bool HasFrames() { return Flag(9); }
    void ControlUnderMouse(Batch&) { std::printf(" C"); }
    void FrameTime(Batch&) { std::printf(" Q"); }
    void Statistics(Batch&,float x,float y,float dx,float dy) { Network(x,y,dx,dy); }
    void RenderHook() {
        Check(batch.use_count()==1);
        if (Flag(10)) std::printf(" H");
    }
    WindowSize HeadSize(U h) { Check(h==Head() && batch.use_count()==2);return {Width(),Height()}; }
    Face* GetFont(int size,const char* name) { std::printf(" A%d,%s",size,name);return &face; }
    void TimeBar(Batch&,float x,float y,float w,float h,float time) { Graph(x,y,w,h,time); }
    void Bandwidth(Batch&,int x,int y,int w,int h) { hud::Bandwidth(x,y,w,h); }
    void Execute() {
        using S=SceneRenderSettings;
        S::ui=Flag(0); S::showFrameTime=Flag(1); S::showFrameTimes=Flag(2);
        S::showNetworkStats=Flag(3); S::showBandwidthUsage=Flag(4); S::showControlUnderMouse=Flag(5);
        S::enableHook=Flag(6); S::frameTimeSeconds=History(); hasUI=Flag(7);
        SceneFrameTime::seconds=Elapsed();
        *batch=Batch{};
        batch->pending=trial%3;
        SceneHud::Submit(*this,Head(),{Width()+3,Height()+7},batch);
        Check(batch.use_count()==1);
        Matrices(&batch->projection,&batch->view);
    }
};
} // namespace hud
int main(int argc,char** argv) { return hud::Run<hud::Native>(argc,argv); }
