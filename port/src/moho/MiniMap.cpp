#include "MiniMap.h"
#include "MiniMapDraw.h"
#include "BatchCache.h"
#include "PrimBatcher.h"
#include "QuadPrimitives.h"
#include "STIMap.h"
#include "UnitOverlay.h"
#include "UserFrame.h"
#include "VisionPass.h"
#include <algorithm>

namespace Moho::draw {
namespace mini {
Layout::Layout(gpg::Rect2i area,int w,int h,gpg::Rect2f bounds) : content(bounds) {
    uv={float(area.x0)/w,float(area.y0)/h,float(area.x1)/w,float(area.y1)/h};
    const int dx=area.x1-area.x0,dy=area.y1-area.y0;
    auto fit=[](float& a,float& b,int shorter,int longer) {
        float size=b-a;
        int middle=int(a)-int(size*-.5f);
        float span=size*(float(shorter)/float(longer));
        a=float(middle-int(span*.5f));
        b=float(middle-int(span*-.5f));
    };
    if (dx>dy) fit(content.y0,content.y1,dy,dx);
    if (dy>dx) fit(content.x0,content.x1,dx,dy);
}
void Layout::Screen(PrimitiveBatch& batch,float w,float h) const {
    batch.SetProjection({{{2/w,0,0,0},{0,-2/h,0,0},{0,0,-.5f,0},
                          {-1-1/w,1+1/h,.5f,1}}});
    batch.SetView({{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}});
}
void Layout::Layer(PrimitiveBatch& batch) const {
    DrawClippedQuad(batch,content,uv,content,~0u);
    batch.Flush();
}

void DrawOutline(OutlineTarget& target,const Camera& mini,const Camera* view,float y,bool primary) {
    if (!view) return;
    auto& batch=target.Queue();
    target.Bind(primary ? "TYellow" : "TRed",0xffff0000u);
    batch.SetView(mini.matrices.view);
    batch.SetProjection(mini.matrices.projection);
    const Point2 corners[]={{0,0},{1,0},{1,1},{0,1}};
    TextureVertex vertex[4];
    for (unsigned i=0;i<4;++i) {
        auto ray=view->ScreenRay(corners[i],{0,0,1,1});
        vertex[i].position=IntersectPlane(ray,{{0,1,0},y});
        vertex[i].texCoord={0,0};
    }
    for (unsigned i=0;i<4;++i) batch.DrawLine(vertex[i],vertex[(i+1)%4]);
    batch.Flush();
}
} // namespace mini

namespace {
struct Outline final : mini::OutlineTarget {
    UnitOverlay& overlay;
    explicit Outline(UnitOverlay& o):overlay(o) {}
    PrimitiveBatch& Queue() override { return overlay.Primitives(); }
    void Bind(const char* name,unsigned color) override {
        auto& b=overlay.Primitives();
        b.Select(name);
        b.SetTexture(overlay.Textures().Solid(color));
    }
};
struct Restore {
    gpg::gal::Renderer& renderer;
    PrimBatcher& batch;
    gpg::gal::Viewport viewport{};
    Restore(gpg::gal::Renderer& r,PrimBatcher& b):renderer(r),batch(b) {
        batch.Flush();
        renderer.GetViewport(viewport);
    }
    ~Restore() {
        batch.ReleaseTextures();
        renderer.SetViewport(viewport);
    }
};
} // namespace

bool MiniMap::Load(ID3DDeviceResources& device,const std::string& base) {
    image=device.LoadTexture((base+".minimap.dds").c_str(),nullptr,false);      // 0xbe3c38
    return bool(image);
}
bool MiniMap::Ready() const { return image && image->IsReady(); }

gpg::Rect2f MiniMap::Content(const STIMap& map,gpg::Rect2f bounds) {
    return mini::Layout(map.PlayableArea(),map.Width(),map.Height(),bounds).content;
}
Point2 MiniMap::WorldAt(const STIMap& map,gpg::Rect2f bounds,Point2 pixel) {
    auto r=Content(map,bounds);
    const auto& a=map.PlayableArea();
    auto coord=[](float p,float lo,float hi,int start,int end) {
        float t=hi>lo ? std::clamp((p-lo)/(hi-lo),0.f,1.f) : .5f;
        return float(start)+float(end-start)*t;
    };
    return {coord(pixel.x,r.x0,r.x1,a.x0,a.x1),coord(pixel.y,r.y0,r.y1,a.y0,a.y1)};
}

bool MiniMap::Draw(UnitOverlay& overlay,UserFrameReceiver& frame,const UserOrderContext& orders,
                   const STIMap& map,const Camera& main,const VisionPass& vision,
                   gpg::Rect2f bounds,float fraction,float focusHeight,
                   const IResources* deposits,float elapsed) {
    icons=0;
    using namespace gpg::gal;
    auto* r=dynamic_cast<Renderer*>(Device::GetInstance());
    if (!r || !Ready()) return false;
    const auto& p=map.PlayableArea();
    mini::Layout layout(p,map.Width(),map.Height(),bounds);
    auto area=layout.content;
    auto& batch=overlay.Primitives();
    Restore save(*r,batch);
    const auto& full=save.viewport;
    if (area.x0<0 || area.y0<0 || area.x1>full.width || area.y1>full.height ||
        area.x1-area.x0<1 || area.y1-area.y0<1 || p.x1<=p.x0 || p.y1<=p.y0) return false;

    layout.Screen(batch,float(full.width),float(full.height));
    batch.Select("TAlphaBlendLinearSampleNoDepth");
    batch.SetSheet(image);
    layout.Layer(batch);
    if (auto mask=vision.Mask()) {
        batch.Select("TMinimapFog");
        batch.SetTarget(mask);
        layout.Layer(batch);
    }
    batch.ReleaseTextures();
    const float w=area.x1-area.x0,h=area.y1-area.y0;
    r->SetViewport({unsigned(area.x0),unsigned(area.y0),unsigned(w),unsigned(h),0,1});
    Camera camera;
    gpg::Vector3 focus{(p.x0+p.x1)*.5f,0,(p.y0+p.y1)*.5f};
    camera.SetViewport({area.x0,area.y0},{w,h});
    camera.SetOrthographic(p.x1-p.x0,p.y1-p.y0,1,4096);
    camera.SetLookAt({focus.x,2048,focus.z},focus,{0,0,-1});
    bool ok=true;
    if (deposits) ok=overlay.DrawResources(camera,*deposits,map,elapsed);
    float distance=float(std::max(p.x1-p.x0,p.y1-p.y0));
    StrategicIconFrame view{camera,focus,frame.FocusArmy(),fraction,false,distance,distance,{}};
    auto settings=defaultStrategicIcons;
    settings.always=true;
    if (!overlay.DrawIcons(frame,orders,view,settings)) ok=false;
    icons=overlay.IconCount();
    Outline outline(overlay);
    mini::DrawOutline(outline,camera,&main,focusHeight,true);
    return ok;
}
} // namespace Moho::draw
