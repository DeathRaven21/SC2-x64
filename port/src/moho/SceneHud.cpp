#include "SceneHud.h"
#include "BandwidthGraph.h"
#include "D3DDevice.h"
#include "PrimBatcher.h"
#include "RenderViewport.h"
#include "TimeBarDraw.h"

namespace Moho::draw {
void SceneHud::Draw(WRenViewport& viewport,unsigned head,WindowSize size) {
    struct Renderer {
        SceneHud& hud;
        RenderViewportHost& host;
        void FullViewport(WindowSize size) {
            host.Device().SetViewport({0,0},{unsigned(size.width),unsigned(size.height)},0,1);
        }
        Maui* GetUI() const { return hud.maui; }
        Network* GetNetwork() const { return hud.network; }
        WindowSize HeadSize(unsigned head) { return host.HeadSize(head); }
        CD3DFont::Ptr GetFont(int height,const char* name) { return host.GetFont(height,name); }
        void Scenes(unsigned head,PrimBatcher& batch,WindowSize size) {
            if (!hud.painter) return;
            auto state=hud.state;
            state.width=size.width;
            state.height=size.height;
            hud.painter->Draw(batch,ui::SceneDisplay::Get(),head,state);
        }
        void TimeBar(PrimBatcher& batch,float x,float y,float w,float h,float seconds) {
            DrawTimeBar(batch,x,y,w,h,seconds);
        }
        void Bandwidth(PrimBatcher& batch,int x,int y,int w,int h) {
            if (hud.bandwidth) hud.bandwidth(batch,x,y,w,h);
            else if (hud.clients) DrawBandwidth(batch,hud.clients,x,y,w,h);
        }
        void RenderHook() { if (hud.hook) hud.hook(); }
    } renderer{*this,viewport.host};
    Submit(renderer,head,size,viewport.batch);
}
} // namespace Moho::draw
