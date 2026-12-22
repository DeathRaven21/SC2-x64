#pragma once
#include "SceneRender.h"
#include "TextureVertex.h"
#include "UISceneDisplay.h"
#include "UISceneDraw.h"
#include "ViewportList.h"
#include "WindowHost.h"
#include "gpg/Str.h"
#include <functional>

namespace Moho {
class WRenViewport;
class IClientManager;
namespace draw {

// The active UI, session statistics and render hook may change during a
// frame. Only the batch reference for the statistics pass is retained.
struct SceneHud {
    struct Maui {
        virtual ~Maui()=default;
        virtual void BeforeScenes(unsigned,PrimBatcher&)=0;
        virtual void AfterScenes(unsigned,PrimBatcher&)=0;
        virtual bool HasFrames() const=0;
        virtual void ControlUnderMouse(PrimBatcher&)=0;
    };
    struct Network {
        virtual ~Network()=default;
        virtual void FrameTime(PrimBatcher&)=0;
        virtual void Statistics(PrimBatcher&,float x,float y,float dx,float dy)=0;
    };
    Maui* maui=nullptr;
    Network* network=nullptr;
    ui::ScenePainter* painter=nullptr;
    ui::ScenePainter::State state{};
    std::function<void(PrimBatcher&,int,int,int,int)> bandwidth;
    std::function<void()> hook;
    IClientManager* clients=nullptr;

    void Draw(WRenViewport&,unsigned head,WindowSize);
    template<class Host,class Batch>
    static void Submit(Host& host,unsigned head,WindowSize size,const std::shared_ptr<Batch>& batch) { // 0xa019a0
        host.FullViewport(size);
        if (SceneRenderSettings::ui && batch) {
            if (auto* u=host.GetUI()) u->BeforeScenes(head,*batch);
            if (batch) host.Scenes(head,*batch,size);
            if (auto* u=host.GetUI(); u && batch) u->AfterScenes(head,*batch);
        }
        if (batch) DrawStatistics(host,head,batch);
        if (SceneRenderSettings::enableHook) host.RenderHook();
    }

    template<class Host,class Batch>
    static void DrawStatistics(Host& host,unsigned head,std::shared_ptr<Batch> batch) { // 0xa04ff0
        using S=SceneRenderSettings;
        if (!S::showFrameTime && !S::showFrameTimes && !S::showNetworkStats &&
            !S::showBandwidthUsage && !S::showControlUnderMouse) return;
        batch->Select("TAlphaBlendLinearSampleNoDepth");
        const auto size=host.HeadSize(head);
        int w=size.width,h=size.height;
        ui::SceneDisplay::SetProjection(*batch,w,h);
        if (S::showFrameTime) {
            auto font=host.GetFont(20,"Arial");
            if (font) {
                double elapsed=SceneFrameTime::seconds;
                font->Draw(gpg::STR_Printf("%.1f ms",elapsed*1000.).c_str(),*batch,TextureUV{2,32},~0u);
                font->Draw(gpg::STR_Printf("%.1f fps",1./elapsed).c_str(),*batch,TextureUV{2,64},~0u);
            }
            if (auto* network=host.GetNetwork()) network->FrameTime(*batch);
        }
        if (S::showFrameTimes)
            host.TimeBar(*batch,w*.25f,h*.25f,w*.5f,h*.5f,S::frameTimeSeconds);
        if (S::showNetworkStats)
            if (auto* network=host.GetNetwork()) network->Statistics(*batch,float(w-25),25,1,0);
        if (S::showBandwidthUsage) {
            int x=int(unsigned(w)*3u)/4;
            host.Bandwidth(*batch,x,(h-h/3)/2,w-x-25,h/3);
        }
        if (S::showControlUnderMouse)
            if (auto* u=host.GetUI();u && u->HasFrames()) u->ControlUnderMouse(*batch);
        batch->Flush();
    }
};
} // namespace draw
} // namespace Moho
